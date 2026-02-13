#pragma once

#include <atomic>
#include <mutex>
#include <string>
#include <thread>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "voiceinput/Types.h"

namespace voiceinput {

class UiOverlay {
 public:
  UiOverlay();
  ~UiOverlay();

  bool Start();
  void Stop();
  void SetState(UiState state, const std::wstring& message = L"");

 private:
  static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM w_param, LPARAM l_param);
  void ThreadMain();
  std::wstring BuildLabel() const;
  void RefreshLabel();

  std::atomic<bool> running_{false};
  std::thread ui_thread_{};
  DWORD ui_thread_id_{0};
  HWND hwnd_{nullptr};

  mutable std::mutex mu_{};
  UiState state_{UiState::Idle};
  std::wstring message_{};
};

}  // namespace voiceinput
