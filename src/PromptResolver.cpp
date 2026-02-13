#include "voiceinput/PromptResolver.h"

#include <algorithm>
#include <cctype>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>

namespace voiceinput {
namespace {

std::string ToLower(std::string value) {
  std::transform(value.begin(), value.end(), value.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return value;
}

std::string WideToUtf8(const std::wstring& wide) {
  if (wide.empty()) {
    return {};
  }
  const int size = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()),
                                       nullptr, 0, nullptr, nullptr);
  std::string out(size, '\0');
  WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), out.data(), size,
                      nullptr, nullptr);
  return out;
}

std::string Basename(const std::string& path) {
  const auto pos = path.find_last_of("/\\");
  if (pos == std::string::npos) {
    return path;
  }
  return path.substr(pos + 1);
}

std::string ActiveProcessNameLower() {
  HWND hwnd = GetForegroundWindow();
  if (hwnd == nullptr) {
    return {};
  }

  DWORD pid = 0;
  GetWindowThreadProcessId(hwnd, &pid);
  if (pid == 0) {
    return {};
  }

  HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
  if (process == nullptr) {
    return {};
  }

  std::vector<wchar_t> buffer(1024);
  DWORD size = static_cast<DWORD>(buffer.size());
  std::string lower_name;
  if (QueryFullProcessImageNameW(process, 0, buffer.data(), &size) != 0) {
    const std::wstring path(buffer.data(), size);
    lower_name = ToLower(Basename(WideToUtf8(path)));
  }
  CloseHandle(process);
  return lower_name;
}

}  // namespace

PromptResolver::PromptResolver(const AppConfig& config) : config_(config) {}

std::string PromptResolver::ResolvePromptForActiveWindow() {
  const std::string process_name = ActiveProcessNameLower();
  if (!process_name.empty()) {
    const auto exact_it = config_.prompts.find(process_name);
    if (exact_it != config_.prompts.end()) {
      return exact_it->second;
    }

    // Backward compatibility: case-sensitive key as configured.
    const auto raw_it = config_.prompts.find(Basename(process_name));
    if (raw_it != config_.prompts.end()) {
      return raw_it->second;
    }
  }
  return config_.DefaultPrompt();
}

}  // namespace voiceinput
