#pragma once

#include <string>

namespace voiceinput {

class IPromptResolver {
 public:
  virtual ~IPromptResolver() = default;
  virtual std::string ResolvePromptForActiveWindow() = 0;
};

}  // namespace voiceinput
