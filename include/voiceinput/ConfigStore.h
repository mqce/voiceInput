#pragma once

#include <string>

#include "voiceinput/Config.h"

namespace voiceinput {

class ConfigStore {
 public:
  AppConfig Load(const std::string& path) const;
};

}  // namespace voiceinput
