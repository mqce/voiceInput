#pragma once

#include "voiceinput/Types.h"

namespace voiceinput {

class IAudioCapture {
 public:
  virtual ~IAudioCapture() = default;
  virtual void StartCapture() = 0;
  virtual AudioBuffer StopCapture() = 0;
  virtual AudioBuffer GetCapturedAudioSnapshot() const = 0;
  virtual bool IsCapturing() const = 0;
  virtual int SampleRate() const = 0;
};

}  // namespace voiceinput
