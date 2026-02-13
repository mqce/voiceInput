#pragma once

#include <atomic>
#include <functional>
#include <string>
#include <thread>
#include <vector>

namespace voiceinput {

class HotkeyService {
 public:
  using Callback = std::function<void()>;

  HotkeyService();
  ~HotkeyService();

  bool Start(const std::string& hotkey_name, Callback on_down, Callback on_up);
  void Stop();

 private:
  bool ParseHotkeySpec(const std::string& hotkey_name);
  void WorkerMain();

  std::atomic<bool> running_{false};
  std::thread worker_{};
  std::vector<int> required_keys_{};
  bool require_ctrl_{false};
  bool require_shift_{false};
  bool require_alt_{false};
  bool require_win_{false};
  Callback on_down_{};
  Callback on_up_{};
};

}  // namespace voiceinput
