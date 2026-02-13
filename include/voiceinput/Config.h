#pragma once

#include <string>
#include <unordered_map>

namespace voiceinput {

struct ApiSettings {
  std::string provider{"google"};
  std::string api_key{};
  std::string model{"gemini-1.5-flash"};
};

struct AudioSettings {
  int sample_rate{16000};
  int channels{1};
  int preroll_ms{300};
};

struct SttSettings {
  std::string model_path{"./models/ggml-small.bin"};
  bool use_gpu{true};
  std::string decode_mode{"greedy"};
  int beam_size{5};
  std::string language{"ja"};
  bool streaming_enabled{true};
  int chunk_ms{1000};
  int overlap_ms{220};
  int min_chunk_ms{350};
  int context_chars{120};
};

struct AppConfig {
  ApiSettings api_settings{};
  std::string hotkey{"VK_F1"};
  AudioSettings audio{};
  SttSettings stt{};
  std::unordered_map<std::string, std::string> prompts{};

  std::string DefaultPrompt() const {
    const auto it = prompts.find("default");
    if (it != prompts.end()) {
      return it->second;
    }
    return "Remove fillers, add punctuation, and rewrite into natural Japanese.";
  }
};

}  // namespace voiceinput
