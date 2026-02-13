#pragma once

#include <string>

#include "voiceinput/Types.h"

namespace voiceinput {

class ISttService {
 public:
  virtual ~ISttService() = default;
  virtual std::string Transcribe(const AudioBuffer& audio, int sample_rate) = 0;
};

}  // namespace voiceinput
