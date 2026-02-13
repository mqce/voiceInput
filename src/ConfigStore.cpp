#include "voiceinput/ConfigStore.h"

#include <stdexcept>

#include <yaml-cpp/yaml.h>

namespace voiceinput {
namespace {

template <typename T>
void ReadIfPresent(const YAML::Node& node, const char* key, T& out) {
  if (node[key]) {
    out = node[key].as<T>();
  }
}

}  // namespace

AppConfig ConfigStore::Load(const std::string& path) const {
  YAML::Node root = YAML::LoadFile(path);
  AppConfig config;

  if (const auto api = root["api_settings"]) {
    ReadIfPresent(api, "provider", config.api_settings.provider);
    ReadIfPresent(api, "api_key", config.api_settings.api_key);
    ReadIfPresent(api, "model", config.api_settings.model);
  }

  ReadIfPresent(root, "hotkey", config.hotkey);

  if (const auto audio = root["audio"]) {
    ReadIfPresent(audio, "sample_rate", config.audio.sample_rate);
    ReadIfPresent(audio, "channels", config.audio.channels);
    ReadIfPresent(audio, "preroll_ms", config.audio.preroll_ms);
  }

  if (const auto stt = root["stt"]) {
    ReadIfPresent(stt, "model_path", config.stt.model_path);
    ReadIfPresent(stt, "use_gpu", config.stt.use_gpu);
    ReadIfPresent(stt, "decode_mode", config.stt.decode_mode);
    ReadIfPresent(stt, "beam_size", config.stt.beam_size);
    ReadIfPresent(stt, "language", config.stt.language);
    ReadIfPresent(stt, "streaming_enabled", config.stt.streaming_enabled);
    ReadIfPresent(stt, "chunk_ms", config.stt.chunk_ms);
    ReadIfPresent(stt, "overlap_ms", config.stt.overlap_ms);
    ReadIfPresent(stt, "min_chunk_ms", config.stt.min_chunk_ms);
    ReadIfPresent(stt, "context_chars", config.stt.context_chars);
  }

  if (const auto prompts = root["prompts"]) {
    for (const auto& entry : prompts) {
      config.prompts[entry.first.as<std::string>()] = entry.second.as<std::string>();
    }
  }

  if (config.audio.sample_rate <= 0) {
    throw std::runtime_error("audio.sample_rate must be positive");
  }
  if (config.audio.channels <= 0) {
    throw std::runtime_error("audio.channels must be positive");
  }
  if (config.stt.beam_size <= 0) {
    throw std::runtime_error("stt.beam_size must be positive");
  }
  if (config.stt.chunk_ms < 300) {
    throw std::runtime_error("stt.chunk_ms must be >= 300");
  }
  if (config.stt.overlap_ms < 0) {
    throw std::runtime_error("stt.overlap_ms must be >= 0");
  }
  if (config.stt.overlap_ms >= config.stt.chunk_ms) {
    throw std::runtime_error("stt.overlap_ms must be less than stt.chunk_ms");
  }
  if (config.stt.min_chunk_ms <= 0) {
    throw std::runtime_error("stt.min_chunk_ms must be positive");
  }
  if (config.stt.min_chunk_ms > config.stt.chunk_ms) {
    throw std::runtime_error("stt.min_chunk_ms must be <= stt.chunk_ms");
  }
  if (config.stt.context_chars < 0) {
    throw std::runtime_error("stt.context_chars must be >= 0");
  }
  if (config.stt.decode_mode != "greedy" && config.stt.decode_mode != "beam") {
    throw std::runtime_error("stt.decode_mode must be 'greedy' or 'beam'");
  }
  if (config.stt.language.empty()) {
    throw std::runtime_error("stt.language must not be empty");
  }

  return config;
}

}  // namespace voiceinput
