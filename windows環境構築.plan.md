---
name: Windows環境構築
overview: 基本設計書の技術スタックに合わせ、Windows上でC++20アプリをビルド・実行できる開発環境を整備します。wingetとCUDA優先方針で、依存導入からビルド確認までを段階的に実施します。
todos:
  - id: preflight-check
    content: Windows環境・GPU・既存ツールの事前チェックを実施
    status: completed
  - id: install-build-tools
    content: wingetでBuild Tools/CMake/Ninja/Gitを導入
    status: completed
  - id: install-cuda
    content: CUDA Toolkit導入とnvcc動作確認
    status: completed
  - id: setup-deps
    content: vcpkg導入とyaml-cpp/nlohmann-jsonをセットアップ
    status: completed
  - id: verify-build
    content: CMake configure/buildで初回ビルド検証
    status: completed
isProject: false
---

# Windows環境構築プラン

## 目的

`[c:\repos\voiceInput\基本設計書.md](c:\repos\voiceInput\基本設計書.md)` に基づき、以下を満たす開発環境を構築します。

- C++20 / CMake / Win32 API 開発
- `whisper.cpp` を CUDA 優先で利用可能
- `yaml-cpp` / `nlohmann/json` など依存の解決
- リポジトリの初回ビルド確認

## 実施ステップ

1. **事前チェック**

- OSバージョン、GPU、`winget`、Visual Studio系の既存インストール有無を確認
- 既存環境との差分を記録し、重複導入を回避

1. **ビルド基盤の導入（winget）**

- Visual Studio 2022 Build Tools（`Desktop development with C++` 相当）
- CMake（最新版）
- Ninja（必要に応じて）
- Git（未導入の場合）

1. **CUDAツールチェーン導入**

- NVIDIA Driver / CUDA Toolkit の導入状態を確認
- 未導入なら CUDA Toolkit を導入
- `nvcc --version` で有効化確認

1. **C++依存ライブラリ方針の確定と導入**

- `yaml-cpp` と `nlohmann/json` の取り込み方式を確認（vcpkg優先）
- `vcpkg` を導入し、必要パッケージをインストール
- CMake toolchain の参照設定を確立

1. **STT関連（whisper.cpp）対応確認**

- CUDA有効ビルドに必要なCMakeオプションを確認
- モデル配置先（例: `models/`）の準備方針を決定

1. **リポジトリのビルド検証**

- CMake configure / build を実行
- 最小ターゲットのビルド完了を確認
- 失敗時は不足依存・PATH・CMake設定を修正

1. **実行前チェックリスト作成**

- `config.yaml` に必要な初期値（APIキー、モデルパス等）を確認
- 今後の実装着手用に、再現可能なセットアップ手順を簡潔に残す

## 想定リスクと対策

- **CUDA互換性不一致**: GPUドライバ/Toolkitの組み合わせを先に確認し、非対応時はCPUビルドへフォールバック
- **Visual Studioコンポーネント不足**: Build Toolsに必要ワークロード・MSVC・Windows SDKを明示して再導入
- **依存解決の揺れ**: `vcpkg` + CMake toolchain を固定して再現性を確保

## 完了条件

- CMake configure/build がローカルで成功
- CUDAが利用可能（またはCPUフォールバック手順が確立）
- 実装着手に必要な主要ツールと依存がすべて利用可能

