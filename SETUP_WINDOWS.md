# Windows Setup (voiceInput)

## 1) Prerequisites

- Windows 10/11 (x64)
- Administrator PowerShell
- NVIDIA GPU (optional, for CUDA acceleration)

## 2) Required Tools

This environment was verified with:

- Visual Studio Build Tools 2022 (`Microsoft.VisualStudio.2022.BuildTools`)
- CMake
- Ninja
- Git
- NVIDIA CUDA Toolkit 13.1 (`nvcc` available)

## 3) vcpkg Setup

```powershell
git clone https://github.com/microsoft/vcpkg "c:\repos\voiceInput\tools\vcpkg"
& "c:\repos\voiceInput\tools\vcpkg\bootstrap-vcpkg.bat" -disableMetrics
& "c:\repos\voiceInput\tools\vcpkg\vcpkg.exe" install yaml-cpp:x64-windows nlohmann-json:x64-windows
```

- **NVIDIA GPU を使う場合**（推奨）:  
  `& "c:\repos\voiceInput\tools\vcpkg\vcpkg.exe" install whisper-cpp[cuda]:x64-windows`  
  （CUDA Toolkit を事前にインストールし、`nvcc` が使える状態にしておく）
- **CPU のみ**の場合:  
  `& "c:\repos\voiceInput\tools\vcpkg\vcpkg.exe" install whisper-cpp:x64-windows`

## 4) CMake Toolchain

Use this toolchain in project configure:

`c:/repos/voiceInput/tools/vcpkg/scripts/buildsystems/vcpkg.cmake`

Recommended options:

- `-DVCPKG_TARGET_TRIPLET=x64-windows`
- Visual Studio generator: `-G "Visual Studio 17 2022" -A x64`

## 5) Smoke Build Command

```powershell
cmake -S "c:/repos/voiceInput/env-smoke" -B "c:/repos/voiceInput/env-smoke/build-vs" `
  -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_TOOLCHAIN_FILE="c:/repos/voiceInput/tools/vcpkg/scripts/buildsystems/vcpkg.cmake" `
  -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build "c:/repos/voiceInput/env-smoke/build-vs" --config Release
& "c:/repos/voiceInput/env-smoke/build-vs/Release/voiceinput_env_smoke.exe"
```

Expected output:

`{"app":"voiceInput","status":"ok"}`

## 6) Build App (Phase 1)

```powershell
cmake -S "c:/repos/voiceInput" -B "c:/repos/voiceInput/build-vs" `
  -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_TOOLCHAIN_FILE="c:/repos/voiceInput/tools/vcpkg/scripts/buildsystems/vcpkg.cmake" `
  -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build "c:/repos/voiceInput/build-vs" --config Release
```

Main executable:

`c:/repos/voiceInput/build-vs/Release/voiceinput.exe`

## 7) Runtime Checklist

- **設定ファイル**: `config.sample.yaml` を `config.yaml` にコピーし、以下を編集してください。  
  （`config.yaml` は Git で管理されません）
- Prepare `config.yaml` with:
  - `api_settings.api_key`
  - `api_settings.model` (`gemini-1.5-flash`)
  - `stt.model_path` (example: `./models/ggml-kotoba-whisper-v1.0.bin`)
  - `stt.use_gpu` (`true` for CUDA)
  - `stt.beam_size` (example: `5`)
  - `stt.language` (example: `ja`)
  - `hotkey` and `prompts` mappings
- Place whisper model files under `models/` (or update `stt.model_path`).
- Run from repo root so relative paths in `config.yaml` resolve correctly.

Recommended STT (Japanese-focused) example:

```yaml
stt:
  model_path: ./models/ggml-kotoba-whisper-v1.0.bin
  use_gpu: true
  beam_size: 5
  language: ja
```

## 8) Run

```powershell
cd "c:/repos/voiceInput"
& "c:/repos/voiceInput/build-vs/Release/voiceinput.exe"
```

Runtime behavior (Phase 1):

- Hold configured hotkey (default `VK_F1`) to start capture.
- Release the hotkey to trigger STT -> LLM formatting -> SendInput text injection.
- Press `Ctrl+C` in the console to terminate.

Notes:

- Install `whisper-cpp[cuda]:x64-windows` (NVIDIA GPU) or `whisper-cpp:x64-windows` (CPU only) via vcpkg, then reconfigure/rebuild to enable real STT; otherwise STT runs in placeholder mode.
- If `api_settings.api_key` is not set, LLM refinement is bypassed and STT output is injected directly.

