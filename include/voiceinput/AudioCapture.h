#pragma once

#include <chrono>
#include <mutex>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>

#include "voiceinput/Config.h"
#include "voiceinput/interfaces/IAudioCapture.h"

namespace voiceinput {

class AudioCapture : public IAudioCapture {
 public:
  explicit AudioCapture(const AudioSettings& settings);

  void StartCapture() override;
  AudioBuffer StopCapture() override;
  AudioBuffer GetCapturedAudioSnapshot() const override;
  bool IsCapturing() const override;
  int SampleRate() const override;

 private:
  AudioSettings settings_;
  bool capturing_{false};
  std::chrono::steady_clock::time_point started_at_{};
  HWAVEIN wave_in_handle_{nullptr};
  WAVEHDR wave_header_{};
  std::vector<char> capture_bytes_{};
  mutable std::mutex mutex_{};
};

}  // namespace voiceinput
