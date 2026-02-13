#pragma once

#include <mutex>
#include <string>
#include <vector>

#include "voiceinput/Config.h"
#include "voiceinput/interfaces/ISttService.h"

struct whisper_context;

namespace voiceinput {

class SttService : public ISttService {
 public:
  explicit SttService(const SttSettings& settings);
  ~SttService() override;

  SttService(const SttService&) = delete;
  SttService& operator=(const SttService&) = delete;

  std::string Transcribe(const AudioBuffer& audio, int sample_rate) override;

 private:
  struct ChunkRange {
    size_t start_sample;
    size_t end_sample;
  };

#ifdef VOICEINPUT_HAS_WHISPER
  bool EnsureContextLocked();
  std::string TranscribeChunkLocked(const AudioBuffer& chunk_audio,
                                    const std::string& initial_prompt) const;
#endif
  std::vector<ChunkRange> BuildChunkRanges(const AudioBuffer& audio, int sample_rate) const;
  static std::string MergeChunkText(const std::string& merged, const std::string& next);
  static std::string KeepUtf8Tail(const std::string& text, size_t max_bytes);

  SttSettings settings_;
#ifdef VOICEINPUT_HAS_WHISPER
  std::mutex mutex_;
  ::whisper_context* ctx_{nullptr};
  std::string init_error_{};
#endif
};

}  // namespace voiceinput
