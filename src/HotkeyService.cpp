#include "voiceinput/HotkeyService.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <sstream>
#include <unordered_map>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace voiceinput {
namespace {

std::string ToUpper(std::string value) {
  std::transform(value.begin(), value.end(), value.begin(),
                 [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
  return value;
}

std::vector<std::string> Split(const std::string& input, char delim) {
  std::vector<std::string> out;
  std::stringstream ss(input);
  std::string item;
  while (std::getline(ss, item, delim)) {
    if (!item.empty()) {
      out.push_back(item);
    }
  }
  return out;
}

bool IsPressed(int vkey) { return (GetAsyncKeyState(vkey) & 0x8000) != 0; }

bool IsModifierPressed(const bool left, const bool right) { return left || right; }

}  // namespace

HotkeyService::HotkeyService() = default;
HotkeyService::~HotkeyService() { Stop(); }

bool HotkeyService::Start(const std::string& hotkey_name, Callback on_down, Callback on_up) {
  if (running_.load()) {
    return true;
  }

  if (!ParseHotkeySpec(hotkey_name)) {
    return false;
  }

  on_down_ = std::move(on_down);
  on_up_ = std::move(on_up);
  running_.store(true);
  worker_ = std::thread([this]() { WorkerMain(); });
  return true;
}

void HotkeyService::Stop() {
  if (!running_.exchange(false)) {
    return;
  }
  if (worker_.joinable()) {
    worker_.join();
  }
}

bool HotkeyService::ParseHotkeySpec(const std::string& hotkey_name) {
  required_keys_.clear();
  require_ctrl_ = false;
  require_shift_ = false;
  require_alt_ = false;
  require_win_ = false;

  const auto tokens = Split(ToUpper(hotkey_name), '+');
  if (tokens.empty()) {
    return false;
  }

  static const std::unordered_map<std::string, int> table = {
      {"VK_SPACE", VK_SPACE},
      {"VK_RETURN", VK_RETURN},
      {"VK_TAB", VK_TAB},
      {"VK_ESCAPE", VK_ESCAPE},
  };

  for (const std::string& token : tokens) {
    if (token == "CTRL" || token == "CONTROL") {
      require_ctrl_ = true;
      continue;
    }
    if (token == "SHIFT") {
      require_shift_ = true;
      continue;
    }
    if (token == "ALT") {
      require_alt_ = true;
      continue;
    }
    if (token == "WIN" || token == "WINDOWS") {
      require_win_ = true;
      continue;
    }
    if (token.rfind("VK_F", 0) == 0) {
      try {
        const int n = std::stoi(token.substr(4));
        if (n >= 1 && n <= 24) {
          required_keys_.push_back(VK_F1 + (n - 1));
          continue;
        }
      } catch (...) {
        return false;
      }
      return false;
    }

    const auto it = table.find(token);
    if (it != table.end()) {
      required_keys_.push_back(it->second);
      continue;
    }

    return false;
  }

  // Allow modifier-only combinations like CTRL+WIN.
  return require_ctrl_ || require_shift_ || require_alt_ || require_win_ || !required_keys_.empty();
}

void HotkeyService::WorkerMain() {
  bool last_pressed = false;
  while (running_.load()) {
    bool pressed = true;

    if (require_ctrl_) {
      pressed = pressed && IsModifierPressed(IsPressed(VK_LCONTROL), IsPressed(VK_RCONTROL));
    }
    if (require_shift_) {
      pressed = pressed && IsModifierPressed(IsPressed(VK_LSHIFT), IsPressed(VK_RSHIFT));
    }
    if (require_alt_) {
      pressed = pressed && IsModifierPressed(IsPressed(VK_LMENU), IsPressed(VK_RMENU));
    }
    if (require_win_) {
      pressed = pressed && IsModifierPressed(IsPressed(VK_LWIN), IsPressed(VK_RWIN));
    }
    for (const int key : required_keys_) {
      pressed = pressed && IsPressed(key);
    }

    if (!last_pressed && pressed && on_down_) {
      on_down_();
    }
    if (last_pressed && !pressed && on_up_) {
      on_up_();
    }
    last_pressed = pressed;
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
}

}  // namespace voiceinput
