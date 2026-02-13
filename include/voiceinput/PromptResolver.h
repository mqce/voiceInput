#pragma once

#include "voiceinput/Config.h"
#include "voiceinput/interfaces/IPromptResolver.h"

namespace voiceinput {

class PromptResolver : public IPromptResolver {
 public:
  explicit PromptResolver(const AppConfig& config);

  std::string ResolvePromptForActiveWindow() override;

 private:
  const AppConfig& config_;
};

}  // namespace voiceinput
