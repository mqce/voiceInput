#include <csignal>
#include <iostream>
#include <memory>

#include "voiceinput/AppController.h"
#include "voiceinput/AudioCapture.h"
#include "voiceinput/ConfigStore.h"
#include "voiceinput/HotkeyService.h"
#include "voiceinput/LlmService.h"
#include "voiceinput/PromptResolver.h"
#include "voiceinput/SttService.h"
#include "voiceinput/TextInjector.h"
#include "voiceinput/UiOverlay.h"

namespace {

voiceinput::AppController* g_controller = nullptr;

void SignalHandler(int) {
  if (g_controller != nullptr) {
    g_controller->RequestStop();
  }
}

}  // namespace

int main() {
  try {
    const voiceinput::ConfigStore store;
    const voiceinput::AppConfig config = store.Load("config.yaml");

    voiceinput::HotkeyService hotkey;
    voiceinput::AudioCapture audio(config.audio);
    voiceinput::SttService stt(config.stt);
    voiceinput::PromptResolver resolver(config);
    voiceinput::LlmService llm(config.api_settings);
    voiceinput::TextInjector injector;
    voiceinput::UiOverlay overlay;

    voiceinput::AppController app(hotkey, audio, stt, resolver, llm, injector, overlay, config.stt);
    g_controller = &app;
    std::signal(SIGINT, SignalHandler);

    std::cout << "voiceInput started. Hold " << config.hotkey << " to capture. Ctrl+C to exit.\n";
    const bool ok = app.Run(config.hotkey);
    return ok ? 0 : 1;
  } catch (const std::exception& ex) {
    std::cerr << "Startup failed: " << ex.what() << '\n';
    return 1;
  }
}
