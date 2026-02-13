#include "voiceinput/UiOverlay.h"

#include <chrono>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace voiceinput {
namespace {

constexpr wchar_t kClassName[] = L"VoiceInputOverlayWindowClass";
constexpr UINT kRefreshMessage = WM_APP + 1;

std::wstring StateToText(UiState state) {
  switch (state) {
    case UiState::Idle:
      return L"Idle";
    case UiState::Recording:
      return L"Recording";
    case UiState::Processing:
      return L"Processing";
    case UiState::Done:
      return L"Done";
    case UiState::Error:
      return L"Error";
  }
  return L"Unknown";
}

}  // namespace

UiOverlay::UiOverlay() = default;

UiOverlay::~UiOverlay() { Stop(); }

bool UiOverlay::Start() {
  if (running_.exchange(true)) {
    return true;
  }
  ui_thread_ = std::thread([this]() { ThreadMain(); });

  for (int i = 0; i < 100; ++i) {
    if (hwnd_ != nullptr) {
      return true;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
  return false;
}

void UiOverlay::Stop() {
  if (!running_.exchange(false)) {
    return;
  }
  if (ui_thread_id_ != 0) {
    PostThreadMessageW(ui_thread_id_, WM_QUIT, 0, 0);
  }
  if (ui_thread_.joinable()) {
    ui_thread_.join();
  }
  hwnd_ = nullptr;
  ui_thread_id_ = 0;
}

void UiOverlay::SetState(UiState state, const std::wstring& message) {
  {
    std::lock_guard<std::mutex> lock(mu_);
    state_ = state;
    message_ = message;
  }
  RefreshLabel();
}

LRESULT CALLBACK UiOverlay::WndProc(HWND hwnd, UINT msg, WPARAM w_param, LPARAM l_param) {
  if (msg == WM_NCCREATE) {
    auto* cs = reinterpret_cast<CREATESTRUCTW*>(l_param);
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    return DefWindowProcW(hwnd, msg, w_param, l_param);
  }

  auto* self = reinterpret_cast<UiOverlay*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
  switch (msg) {
    case WM_PAINT: {
      if (self == nullptr) {
        break;
      }
      PAINTSTRUCT ps{};
      HDC hdc = BeginPaint(hwnd, &ps);
      RECT rc{};
      GetClientRect(hwnd, &rc);
      FillRect(hdc, &rc, reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1));
      SetBkMode(hdc, TRANSPARENT);
      const auto text = self->BuildLabel();
      DrawTextW(hdc, text.c_str(), -1, &rc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
      EndPaint(hwnd, &ps);
      return 0;
    }
    case kRefreshMessage:
      InvalidateRect(hwnd, nullptr, TRUE);
      return 0;
    default:
      break;
  }
  return DefWindowProcW(hwnd, msg, w_param, l_param);
}

void UiOverlay::ThreadMain() {
  ui_thread_id_ = GetCurrentThreadId();

  WNDCLASSW wc{};
  wc.lpfnWndProc = UiOverlay::WndProc;
  wc.hInstance = GetModuleHandleW(nullptr);
  wc.lpszClassName = kClassName;
  wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
  RegisterClassW(&wc);

  hwnd_ = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, kClassName, L"voiceInput", WS_POPUP | WS_VISIBLE,
                          CW_USEDEFAULT, CW_USEDEFAULT, 320, 48, nullptr, nullptr,
                          GetModuleHandleW(nullptr), this);

  if (hwnd_ != nullptr) {
    const int screen_w = GetSystemMetrics(SM_CXSCREEN);
    const int screen_h = GetSystemMetrics(SM_CYSCREEN);
    SetWindowPos(hwnd_, HWND_TOPMOST, screen_w - 340, screen_h - 120, 320, 48, SWP_SHOWWINDOW);
  }

  MSG msg{};
  while (running_.load() && GetMessageW(&msg, nullptr, 0, 0) > 0) {
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }

  if (hwnd_ != nullptr) {
    DestroyWindow(hwnd_);
    hwnd_ = nullptr;
  }
}

std::wstring UiOverlay::BuildLabel() const {
  std::lock_guard<std::mutex> lock(mu_);
  const std::wstring state_text = StateToText(state_);
  if (message_.empty()) {
    return L"voiceInput: " + state_text;
  }
  return L"voiceInput: " + state_text + L" - " + message_;
}

void UiOverlay::RefreshLabel() {
  if (hwnd_ != nullptr) {
    PostMessageW(hwnd_, kRefreshMessage, 0, 0);
  }
}

}  // namespace voiceinput
