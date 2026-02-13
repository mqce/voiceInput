#pragma once

#include <string>
#include <vector>

namespace voiceinput {

using AudioBuffer = std::vector<float>;

enum class UiState {
  Idle,
  Recording,
  Processing,
  Done,
  Error
};

}  // namespace voiceinput
