# Model Files

Place whisper model files in this directory and update `stt.model_path` in `config.yaml` if needed.

Example:

- `models/ggml-kotoba-whisper-v1.0.bin` (recommended for Japanese-focused recognition)
- `models/ggml-small.bin`

Recommended config snippet:

```yaml
stt:
  model_path: ./models/ggml-kotoba-whisper-v1.0.bin
  use_gpu: true
  beam_size: 5
  language: ja
```
