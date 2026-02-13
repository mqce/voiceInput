#include "voiceinput/SttService.h"

#include <chrono>
#include <iostream>
#include <sstream>

#ifdef VOICEINPUT_HAS_WHISPER
#include <whisper.h>
#endif

#include <algorithm>
#include <cctype>
#include <thread>

namespace voiceinput {

namespace {

// Removes Whisper's [BLANK_AUDIO] tags (emitted for silent/non-speech) and trims.
std::string StripBlankAudioAndTrim(std::string s) {
  const std::string tag("[BLANK_AUDIO]");
  for (std::string::size_type pos = 0;
       (pos = s.find(tag, pos)) != std::string::npos;
       pos = 0) {
    s.erase(pos, tag.size());
  }
  auto start = std::find_if_not(s.begin(), s.end(), [](unsigned char c) { return std::isspace(c); });
  auto end = std::find_if_not(s.rbegin(), s.rend(), [](unsigned char c) { return std::isspace(c); }).base();
  if (start < end) {
    return std::string(start, end);
  }
  return {};
}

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

SttService::SttService(const SttSettings& settings) : settings_(settings) {}

SttService::~SttService() {
#ifdef VOICEINPUT_HAS_WHISPER
  std::lock_guard<std::mutex> lock(mutex_);
  if (ctx_ != nullptr) {
    whisper_free(ctx_);
    ctx_ = nullptr;
  }
#endif
}

#ifdef VOICEINPUT_HAS_WHISPER
bool SttService::EnsureContextLocked() {
  if (ctx_ != nullptr) {
    return true;
  }
  if (!init_error_.empty()) {
    return false;
  }

  whisper_context_params cparams = whisper_context_default_params();
  cparams.use_gpu = settings_.use_gpu;
  // Disable Flash-Attention: GGML assert (mask padding) fails on some GPUs (e.g. GTX 1650 Ti / Turing). CUDA is still used.
  cparams.flash_attn = false;
  ctx_ = whisper_init_from_file_with_params(settings_.model_path.c_str(), cparams);
  if (ctx_ == nullptr) {
    init_error_ = "[stt] failed to load model: " + settings_.model_path;
    return false;
  }
  return true;
}

std::string SttService::TranscribeChunkLocked(const AudioBuffer& chunk_audio,
                                              const std::string& initial_prompt) const {
  const bool use_beam_search = settings_.decode_mode == "beam";
  const whisper_sampling_strategy strategy =
      use_beam_search ? WHISPER_SAMPLING_BEAM_SEARCH : WHISPER_SAMPLING_GREEDY;
  whisper_full_params params = whisper_full_default_params(strategy);
  if (use_beam_search) {
    params.beam_search.beam_size = settings_.beam_size;
  }
  params.n_threads = static_cast<int>(std::max(1U, std::thread::hardware_concurrency()));
  params.print_progress = false;
  params.print_realtime = false;
  params.print_timestamps = false;
  params.detect_language = false;
  params.no_timestamps = true;
  params.single_segment = true;
  params.no_context = true;
  params.language = settings_.language.c_str();
  params.initial_prompt = initial_prompt.empty() ? nullptr : initial_prompt.c_str();
  params.carry_initial_prompt = false;

  if (whisper_full(ctx_, params, chunk_audio.data(), static_cast<int>(chunk_audio.size())) != 0) {
    return "[stt] inference failed";
  }

  std::string out;
  const int segments = whisper_full_n_segments(ctx_);
  for (int i = 0; i < segments; ++i) {
    out += whisper_full_get_segment_text(ctx_, i);
  }
  return StripBlankAudioAndTrim(out);
}
#endif

std::vector<SttService::ChunkRange> SttService::BuildChunkRanges(const AudioBuffer& audio,
                                                                 int sample_rate) const {
  std::vector<ChunkRange> ranges;
  if (audio.empty() || sample_rate <= 0) {
    return ranges;
  }

  const size_t total_samples = audio.size();
  const size_t chunk_samples = std::max<size_t>(1, MsToSamples(settings_.chunk_ms, sample_rate));
  const size_t overlap_samples = std::min(MsToSamples(settings_.overlap_ms, sample_rate), chunk_samples - 1);
  const size_t min_chunk_samples = std::min(chunk_samples, std::max<size_t>(1, MsToSamples(settings_.min_chunk_ms, sample_rate)));
  const size_t step = std::max<size_t>(1, chunk_samples - overlap_samples);
  for (size_t start = 0; start < total_samples;) {
    const size_t end = std::min(start + chunk_samples, total_samples);
    if (!ranges.empty() && (end - start) < min_chunk_samples) {
      ranges.back().end_sample = total_samples;
      break;
    }
    ranges.push_back({start, end});
    if (end == total_samples) {
      break;
    }
    start += step;
  }

  if (ranges.empty()) {
    ranges.push_back({0, total_samples});
  }
  return ranges;
}

std::string SttService::MergeChunkText(const std::string& merged, const std::string& next) {
  const std::string merged_trimmed = StripBlankAudioAndTrim(merged);
  const std::string next_trimmed = StripBlankAudioAndTrim(next);
  if (merged_trimmed.empty()) {
    return next_trimmed;
  }
  if (next_trimmed.empty()) {
    return merged_trimmed;
  }

  const size_t max_overlap = std::min<size_t>({96, merged_trimmed.size(), next_trimmed.size()});
  for (size_t overlap = max_overlap; overlap > 0; --overlap) {
    const std::string left = merged_trimmed.substr(merged_trimmed.size() - overlap);
    const std::string right = next_trimmed.substr(0, overlap);
    const std::string left_norm = NormalizeForOverlap(left);
    const std::string right_norm = NormalizeForOverlap(right);
    if (!left_norm.empty() && left_norm == right_norm) {
      return merged_trimmed + next_trimmed.substr(overlap);
    }
  }
  return merged_trimmed + next_trimmed;
}

std::string SttService::KeepUtf8Tail(const std::string& text, size_t max_bytes) {
  if (text.size() <= max_bytes) {
    return text;
  }
  size_t start = text.size() - max_bytes;
  while (start < text.size() && (static_cast<unsigned char>(text[start]) & 0xC0U) == 0x80U) {
    ++start;
  }
  return text.substr(start);
}

std::string SttService::Transcribe(const AudioBuffer& audio, int sample_rate) {
  if (audio.empty()) {
    return {};
  }

#ifdef VOICEINPUT_HAS_WHISPER
  const auto started_at = std::chrono::steady_clock::now();
  const std::vector<ChunkRange> ranges = settings_.streaming_enabled ? BuildChunkRanges(audio, sample_rate)
                                                                      : std::vector<ChunkRange>{{0, audio.size()}};
  std::lock_guard<std::mutex> lock(mutex_);
  if (!EnsureContextLocked()) {
    return init_error_;
  }

  std::string merged_text;
  std::string context_tail;
  for (size_t i = 0; i < ranges.size(); ++i) {
    const auto& range = ranges[i];
    if (range.end_sample <= range.start_sample || range.end_sample > audio.size()) {
      continue;
    }
    const auto chunk_started_at = std::chrono::steady_clock::now();
    AudioBuffer chunk_audio(audio.begin() + static_cast<std::ptrdiff_t>(range.start_sample),
                            audio.begin() + static_cast<std::ptrdiff_t>(range.end_sample));
    const std::string chunk_text = TranscribeChunkLocked(chunk_audio, context_tail);
    if (chunk_text == "[stt] inference failed") {
      return chunk_text;
    }
    merged_text = MergeChunkText(merged_text, chunk_text);
    if (settings_.context_chars > 0) {
      context_tail = KeepUtf8Tail(merged_text, static_cast<size_t>(settings_.context_chars));
    } else {
      context_tail.clear();
    }
    const auto chunk_ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - chunk_started_at).count();
    std::clog << "[stt] chunk=" << (i + 1) << "/" << ranges.size() << ", samples="
              << (range.end_sample - range.start_sample) << ", chunk_ms=" << chunk_ms << '\n';
  }
  const auto total_ms =
      std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started_at).count();
  std::clog << "[stt] total_chunks=" << ranges.size() << ", total_samples=" << audio.size()
            << ", total_ms=" << total_ms << '\n';
  return StripBlankAudioAndTrim(merged_text);
#else
  std::ostringstream oss;
  oss << "[stt placeholder] sample_rate=" << sample_rate << ", samples=" << audio.size()
      << ". Install whisper-cpp to enable real transcription.";
  return oss.str();
#endif
}

}  // namespace voiceinput
