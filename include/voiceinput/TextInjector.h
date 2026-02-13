#pragma once

#include "voiceinput/interfaces/ITextInjector.h"

namespace voiceinput {

class TextInjector : public ITextInjector {
 public:
  bool InjectText(const std::wstring& text) override;
};

}  // namespace voiceinput
