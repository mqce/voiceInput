#pragma once

#include <string>

namespace voiceinput {

class ITextInjector {
 public:
  virtual ~ITextInjector() = default;
  virtual bool InjectText(const std::wstring& text) = 0;
};

}  // namespace voiceinput
