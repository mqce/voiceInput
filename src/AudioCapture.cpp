#include "voiceinput/AudioCapture.h"

#include <algorithm>
#include <cstring>

namespace voiceinput {

AudioCapture::AudioCapture(const AudioSettings& settings) : settings_(settings) {}

void AudioCapture::StartCapture() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (capturing_) {
    return;
  }

  // Allocate up to 60 seconds of PCM16 capture buffer.
  constexpr int kMaxCaptureMs = 60 * 1000;
  const int frame_count = (settings_.sample_rate * kMaxCaptureMs) / 1000;
  const int sample_count = frame_count * settings_.channels;
  capture_bytes_.assign(static_cast<size_t>(sample_count) * sizeof(int16_t), 0);

  WAVEFORMATEX format{};
  format.wFormatTag = WAVE_FORMAT_PCM;
  format.nChannels = static_cast<WORD>(settings_.channels);
  format.nSamplesPerSec = static_cast<DWORD>(settings_.sample_rate);
  format.wBitsPerSample = 16;
  format.nBlockAlign = static_cast<WORD>((format.nChannels * format.wBitsPerSample) / 8);
  format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;
  format.cbSize = 0;

  if (waveInOpen(&wave_in_handle_, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
    wave_in_handle_ = nullptr;
    capture_bytes_.clear();
    return;
  }

  std::memset(&wave_header_, 0, sizeof(wave_header_));
  wave_header_.lpData = capture_bytes_.data();
  wave_header_.dwBufferLength = static_cast<DWORD>(capture_bytes_.size());

  if (waveInPrepareHeader(wave_in_handle_, &wave_header_, sizeof(wave_header_)) != MMSYSERR_NOERROR) {
    waveInClose(wave_in_handle_);
    wave_in_handle_ = nullptr;
    capture_bytes_.clear();
    return;
  }
  if (waveInAddBuffer(wave_in_handle_, &wave_header_, sizeof(wave_header_)) != MMSYSERR_NOERROR) {
    waveInUnprepareHeader(wave_in_handle_, &wave_header_, sizeof(wave_header_));
    waveInClose(wave_in_handle_);
    wave_in_handle_ = nullptr;
    capture_bytes_.clear();
    return;
  }
  if (waveInStart(wave_in_handle_) != MMSYSERR_NOERROR) {
    waveInUnprepareHeader(wave_in_handle_, &wave_header_, sizeof(wave_header_));
    waveInClose(wave_in_handle_);
    wave_in_handle_ = nullptr;
    capture_bytes_.clear();
    return;
  }

  started_at_ = std::chrono::steady_clock::now();
  capturing_ = true;
}

AudioBuffer AudioCapture::StopCapture() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!capturing_) {
    return {};
  }
  capturing_ = false;

  if (wave_in_handle_ == nullptr) {
    return {};
  }

  waveInStop(wave_in_handle_);
  waveInReset(wave_in_handle_);

  const DWORD bytes_recorded = wave_header_.dwBytesRecorded;
  waveInUnprepareHeader(wave_in_handle_, &wave_header_, sizeof(wave_header_));
  waveInClose(wave_in_handle_);
  wave_in_handle_ = nullptr;

  if (bytes_recorded < sizeof(int16_t)) {
    capture_bytes_.clear();
    return {};
  }

  const size_t samples = static_cast<size_t>(bytes_recorded / sizeof(int16_t));
  AudioBuffer out(samples, 0.0F);
  const auto* src = reinterpret_cast<const int16_t*>(capture_bytes_.data());
  constexpr float kInvInt16 = 1.0F / 32768.0F;
  for (size_t i = 0; i < samples; ++i) {
    out[i] = static_cast<float>(src[i]) * kInvInt16;
  }
  capture_bytes_.clear();
  return out;
}

AudioBuffer AudioCapture::GetCapturedAudioSnapshot() const {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!capturing_ || wave_in_handle_ == nullptr || capture_bytes_.empty()) {
    return {};
  }
  const DWORD bytes_recorded = std::min<DWORD>(wave_header_.dwBytesRecorded, static_cast<DWORD>(capture_bytes_.size()));
  if (bytes_recorded < sizeof(int16_t)) {
    return {};
  }
  const size_t samples = static_cast<size_t>(bytes_recorded / sizeof(int16_t));
  AudioBuffer out(samples, 0.0F);
  const auto* src = reinterpret_cast<const int16_t*>(capture_bytes_.data());
  constexpr float kInvInt16 = 1.0F / 32768.0F;
  for (size_t i = 0; i < samples; ++i) {
    out[i] = static_cast<float>(src[i]) * kInvInt16;
  }
  return out;
}

bool AudioCapture::IsCapturing() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return capturing_;
}

int AudioCapture::SampleRate() const { return settings_.sample_rate; }

}  // namespace voiceinput
