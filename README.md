# voiceInput

ホットキーで音声をキャプチャし、**音声認識（STT）→ LLM 整形 → テキスト送信**まで行う Windows デスクトップアプリです。  
押している間の音声を認識し、離したタイミングで認識結果をアクティブなウィンドウへそのまま入力します。

## 概要

- **ホットキー**（デフォルト: `Ctrl+Alt+Space`）を**押している間**にマイク音声を録音
- キーを**離す**と、音声を **Whisper**（whisper-cpp）で文字起こし
- オプションで **LLM**（Google Gemini 等）でプロンプトに応じて文章を整形
- 整形後のテキストを **SendInput** でアクティブウィンドウに挿入

アプリごとにプロンプトを切り替えられるため、Slack 用・メール用・コードメモ用など用途別の文体にできます。

## 主な機能

| 機能 | 説明 |
|------|------|
| 音声キャプチャ | ホットキー押下中のみマイク入力（プリロール対応） |
| STT | whisper-cpp（Kotoba-Whisper 等）で日本語対応・ストリーミング対応 |
| LLM 整形 | Gemini API でフィラー除去・句読点補完・敬語／カジュアル化など |
| テキスト送信 | 認識結果をアクティブウィンドウへキー入力として送信 |
| アプリ別プロンプト | フォアグラウンド exe に応じてプロンプトを自動切り替え（Slack / Outlook / コード等） |

## 必要な環境

- **OS**: Windows 10/11（x64）
- **ビルド**: Visual Studio Build Tools 2022、CMake、vcpkg
- **オプション**: NVIDIA GPU + CUDA（STT の GPU 加速用）

詳細なセットアップ手順は [SETUP_WINDOWS.md](SETUP_WINDOWS.md) を参照してください。

## クイックスタート

1. **vcpkg で依存関係をインストール**  
   `yaml-cpp`, `nlohmann-json`, `whisper-cpp`（または `whisper-cpp[cuda]`）

2. **CMake でビルド**
   ```powershell
   cmake -S "c:/repos/voiceInput" -B "c:/repos/voiceInput/build-vs" `
     -G "Visual Studio 17 2022" -A x64 `
     -DCMAKE_TOOLCHAIN_FILE="c:/repos/voiceInput/tools/vcpkg/scripts/buildsystems/vcpkg.cmake" `
     -DVCPKG_TARGET_TRIPLET=x64-windows
   cmake --build "c:/repos/voiceInput/build-vs" --config Release
   ```

3. **設定**  
   `config.sample.yaml` を `config.yaml` にコピーし、  
   `api_key`・`stt.model_path`・ホットキー・プロンプト等を編集。

4. **実行**
   ```powershell
   cd "c:/repos/voiceInput"
   .\build-vs\Release\voiceinput.exe
   ```
   ホットキーを押しながら話し、離すとテキストが入力されます。終了は `Ctrl+C`。

## 設定の概要（config.yaml）

| セクション | 主な項目 |
|------------|----------|
| `api_settings` | `provider`, `api_key`, `model`（例: gemini-1.5-flash） |
| `hotkey` | 押下中に録音するキー（例: `CTRL+ALT+VK_SPACE`） |
| `audio` | `sample_rate`, `channels`, `preroll_ms` |
| `stt` | `model_path`（Whisper モデル）, `use_gpu`, `language`, ストリーミング関連 |
| `prompts` | `default` および exe 別（`slack.exe`, `outlook.exe`, `code.exe` 等）のプロンプト |

`api_key` が未設定の場合は LLM をスキップし、STT 結果をそのまま送信します。

## ドキュメント

- **[SETUP_WINDOWS.md](SETUP_WINDOWS.md)** — Windows での環境構築・ビルド・実行の詳細
- **[READMEdev.md](READMEdev.md)** — 開発用のビルド・実行コマンド例

## ライセンス

MIT License