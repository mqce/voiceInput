#pragma once

#include "voiceinput/Config.h"
#include "voiceinput/interfaces/ILlmService.h"

namespace voiceinput {

class LlmService : public ILlmService {
 public:
  explicit LlmService(const ApiSettings& settings);

  std::string RefineText(const std::string& system_prompt, const std::string& input_text) override;

 private:
  ApiSettings settings_;
};

}  // namespace voiceinput
