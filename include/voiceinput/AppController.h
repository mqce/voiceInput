#pragma once

#include <atomic>
#include <cstddef>
#include <mutex>
#include <string>
#include <thread>

#include "voiceinput/Config.h"
#include "voiceinput/HotkeyService.h"
#include "voiceinput/UiOverlay.h"
#include "voiceinput/interfaces/IAudioCapture.h"
#include "voiceinput/interfaces/ILlmService.h"
#include "voiceinput/interfaces/IPromptResolver.h"
#include "voiceinput/interfaces/ISttService.h"
#include "voiceinput/interfaces/ITextInjector.h"

namespace voiceinput {

class AppController {
 public:
  AppController(HotkeyService& hotkey_service, IAudioCapture& audio_capture, ISttService& stt_service,
                IPromptResolver& prompt_resolver, ILlmService& llm_service, ITextInjector& text_injector,
                UiOverlay& ui_overlay, const SttSettings& stt_settings);
  ~AppController();

  bool Run(const std::string& hotkey_name);
  void RequestStop();

 private:
  void OnHotkeyDown();
  void OnHotkeyUp();
  void StartStreamingLoop();
  void StopStreamingLoop();
  void ProcessStreamingAudio(const AudioBuffer& snapshot, bool flush_tail);
  static std::string MergeChunkText(const std::string& merged, const std::string& next);
  static std::wstring Utf8ToWide(const std::string& utf8);

  HotkeyService& hotkey_service_;
  IAudioCapture& audio_capture_;
  ISttService& stt_service_;
  IPromptResolver& prompt_resolver_;
  ILlmService& llm_service_;
  ITextInjector& text_injector_;
  UiOverlay& ui_overlay_;
  SttSettings stt_settings_;

  std::atomic<bool> running_{false};
  std::atomic<bool> streaming_stop_{true};
  std::thread streaming_worker_;
  std::mutex streaming_mutex_;
  std::string streaming_text_;
  size_t next_chunk_start_sample_{0};
};

}  // namespace voiceinput
