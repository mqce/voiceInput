#pragma once

#include <string>

namespace voiceinput {

class ILlmService {
 public:
  virtual ~ILlmService() = default;
  virtual std::string RefineText(const std::string& system_prompt, const std::string& input_text) = 0;
};

}  // namespace voiceinput
