#include "voiceinput/AppController.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <iostream>
#include <thread>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

namespace voiceinput {
namespace {

size_t MsToSamples(int ms, int sample_rate) {
  if (ms <= 0 || sample_rate <= 0) {
    return 0;
  }
  return static_cast<size_t>((static_cast<int64_t>(ms) * sample_rate) / 1000);
}

void RemoveAll(std::string& text, const std::string& token) {
  if (token.empty()) {
    return;
  }
  std::string::size_type pos = 0;
  while ((pos = text.find(token, pos)) != std::string::npos) {
    text.erase(pos, token.size());
  }
}

std::string NormalizeForOverlap(std::string s) {
  s.erase(std::remove_if(s.begin(), s.end(),
                         [](unsigned char c) { return std::isspace(c) || c == ',' || c == '.' || c == '!' || c == '?'; }),
          s.end());
  RemoveAll(s, "\xE3\x80\x81");
  RemoveAll(s, "\xE3\x80\x82");
  RemoveAll(s, "\xEF\xBC\x8C");
  RemoveAll(s, "\xEF\xBC\x8E");
  RemoveAll(s, "\xEF\xBC\x81");
  RemoveAll(s, "\xEF\xBC\x9F");
  return s;
}

}  // namespace

AppController::AppController(HotkeyService& hotkey_service, IAudioCapture& audio_capture, ISttService& stt_service,
                             IPromptResolver& prompt_resolver, ILlmService& llm_service,
                             ITextInjector& text_injector, UiOverlay& ui_overlay,
                             const SttSettings& stt_settings)
    : hotkey_service_(hotkey_service),
      audio_capture_(audio_capture),
      stt_service_(stt_service),
      prompt_resolver_(prompt_resolver),
      llm_service_(llm_service),
      text_injector_(text_injector),
      ui_overlay_(ui_overlay),
      stt_settings_(stt_settings) {}

AppController::~AppController() { StopStreamingLoop(); }

bool AppController::Run(const std::string& hotkey_name) {
  running_.store(true);

  if (!ui_overlay_.Start()) {
    return false;
  }
  ui_overlay_.SetState(UiState::Idle, L"Press configured hotkey");

  if (!hotkey_service_.Start(
          hotkey_name, [this]() { OnHotkeyDown(); }, [this]() { OnHotkeyUp(); })) {
    ui_overlay_.SetState(UiState::Error, L"Failed to start hotkey");
    return false;
  }

  while (running_.load()) {
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
  }

  hotkey_service_.Stop();
  ui_overlay_.Stop();
  return true;
}

void AppController::RequestStop() { running_.store(false); }

void AppController::OnHotkeyDown() {
  if (audio_capture_.IsCapturing()) {
    return;
  }
  audio_capture_.StartCapture();
  if (stt_settings_.streaming_enabled) {
    StartStreamingLoop();
  }
  ui_overlay_.SetState(UiState::Recording);
}

void AppController::OnHotkeyUp() {
  if (!audio_capture_.IsCapturing()) {
    return;
  }

  ui_overlay_.SetState(UiState::Processing);
  StopStreamingLoop();
  const auto started_at = std::chrono::steady_clock::now();
  const AudioBuffer audio = audio_capture_.StopCapture();
  std::string raw_text;
  if (stt_settings_.streaming_enabled) {
    ProcessStreamingAudio(audio, true);
    {
      std::lock_guard<std::mutex> lock(streaming_mutex_);
      raw_text = streaming_text_;
      streaming_text_.clear();
      next_chunk_start_sample_ = 0;
    }
  } else {
    raw_text = stt_service_.Transcribe(audio, audio_capture_.SampleRate());
  }
  if (raw_text.empty()) {
    ui_overlay_.SetState(UiState::Done, L"No speech");
    return;
  }

  const std::string prompt = prompt_resolver_.ResolvePromptForActiveWindow();
  const std::string refined_text = llm_service_.RefineText(prompt, raw_text);
  const bool ok = text_injector_.InjectText(Utf8ToWide(refined_text));
  const auto total_ms =
      std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started_at).count();
  std::clog << "[app] final_pipeline_ms=" << total_ms << '\n';
  ui_overlay_.SetState(ok ? UiState::Done : UiState::Error, ok ? L"Injected" : L"Inject failed");
}

void AppController::StartStreamingLoop() {
  StopStreamingLoop();
  {
    std::lock_guard<std::mutex> lock(streaming_mutex_);
    streaming_text_.clear();
    next_chunk_start_sample_ = 0;
  }
  streaming_stop_.store(false);
  const int sample_rate = audio_capture_.SampleRate();
  const int poll_ms =
      std::max(40, std::min(150, stt_settings_.chunk_ms > 0 ? static_cast<int>(std::lround(stt_settings_.chunk_ms / 4.0)) : 100));
  streaming_worker_ = std::thread([this, sample_rate, poll_ms]() {
    const auto started_at = std::chrono::steady_clock::now();
    bool first_chunk_logged = false;
    while (!streaming_stop_.load()) {
      if (!audio_capture_.IsCapturing()) {
        break;
      }
      const AudioBuffer snapshot = audio_capture_.GetCapturedAudioSnapshot();
      if (!snapshot.empty()) {
        size_t before = 0;
        {
          std::lock_guard<std::mutex> lock(streaming_mutex_);
          before = next_chunk_start_sample_;
        }
        ProcessStreamingAudio(snapshot, false);
        size_t after = 0;
        {
          std::lock_guard<std::mutex> lock(streaming_mutex_);
          after = next_chunk_start_sample_;
        }
        if (!first_chunk_logged && after != before) {
          const auto first_ms =
              std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started_at).count();
          std::clog << "[app] first_partial_ms=" << first_ms << ", sample_rate=" << sample_rate << '\n';
          first_chunk_logged = true;
        }
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(poll_ms));
    }
  });
}

void AppController::StopStreamingLoop() {
  streaming_stop_.store(true);
  if (streaming_worker_.joinable()) {
    streaming_worker_.join();
  }
}

void AppController::ProcessStreamingAudio(const AudioBuffer& snapshot, bool flush_tail) {
  const int sample_rate = audio_capture_.SampleRate();
  if (snapshot.empty() || sample_rate <= 0) {
    return;
  }

  const size_t chunk_samples = std::max<size_t>(1, MsToSamples(stt_settings_.chunk_ms, sample_rate));
  const size_t overlap_samples = std::min(MsToSamples(stt_settings_.overlap_ms, sample_rate), chunk_samples - 1);
  const size_t step = std::max<size_t>(1, chunk_samples - overlap_samples);
  const size_t min_chunk_samples = std::min(chunk_samples, std::max<size_t>(1, MsToSamples(stt_settings_.min_chunk_ms, sample_rate)));

  std::vector<AudioBuffer> chunks;
  size_t next_start = 0;
  {
    std::lock_guard<std::mutex> lock(streaming_mutex_);
    next_start = next_chunk_start_sample_;
  }

  while (next_start + chunk_samples <= snapshot.size()) {
    chunks.emplace_back(snapshot.begin() + static_cast<std::ptrdiff_t>(next_start),
                        snapshot.begin() + static_cast<std::ptrdiff_t>(next_start + chunk_samples));
    next_start += step;
  }
  if (flush_tail && next_start < snapshot.size() && (snapshot.size() - next_start) >= min_chunk_samples) {
    chunks.emplace_back(snapshot.begin() + static_cast<std::ptrdiff_t>(next_start), snapshot.end());
    next_start = snapshot.size();
  }
  if (chunks.empty()) {
    return;
  }

  std::string merged_local;
  for (const auto& chunk : chunks) {
    const std::string chunk_text = stt_service_.Transcribe(chunk, sample_rate);
    merged_local = MergeChunkText(merged_local, chunk_text);
  }

  std::lock_guard<std::mutex> lock(streaming_mutex_);
  streaming_text_ = MergeChunkText(streaming_text_, merged_local);
  next_chunk_start_sample_ = next_start;
}

std::string AppController::MergeChunkText(const std::string& merged, const std::string& next) {
  if (merged.empty()) {
    return next;
  }
  if (next.empty()) {
    return merged;
  }

  const size_t max_overlap = std::min<size_t>({96, merged.size(), next.size()});
  for (size_t overlap = max_overlap; overlap > 0; --overlap) {
    const std::string left = merged.substr(merged.size() - overlap);
    const std::string right = next.substr(0, overlap);
    const std::string left_norm = NormalizeForOverlap(left);
    const std::string right_norm = NormalizeForOverlap(right);
    if (!left_norm.empty() && left_norm == right_norm) {
      return merged + next.substr(overlap);
    }
  }
  return merged + next;
}

std::wstring AppController::Utf8ToWide(const std::string& utf8) {
  if (utf8.empty()) {
    return {};
  }
  const int size = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), nullptr, 0);
  std::wstring out(size, L'\0');
  MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), out.data(), size);
  return out;
}

}  // namespace voiceinput
