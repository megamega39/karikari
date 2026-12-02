# karikari

Windows 向けの画像・動画・音声ビューア。ツリービューでフォルダや書庫を直感的に操作しながら、画像や動画をサクサク閲覧できます。

![karikari screenshot](sample.png)

## 特徴

- **書庫対応** — CBZ / CBR / ZIP / RAR / 7z をそのまま見開き表示。右綴じ・左綴じ切替対応
- **フォルダツリー** — 左側のツリービューでフォルダを自由に行き来。エクスプローラー感覚でファイルを探せる
- **画像ビューア** — JPEG, PNG, WebP, AVIF, GIF アニメーション, TIFF など主要フォーマットに対応。GIF・WebP のアニメーション再生にも対応
- **動画・音声プレイヤー** — MP4, MKV, WebM などの動画や MP3, FLAC, WAV などの音声もそのまま再生。速度変更・ループ・音量調節付き
- **高速描画** — Direct2D によるGPU描画で大きな画像もなめらかに表示
- **先読み** — 次のページをバックグラウンドで先読み。ページ送りで待たされない
- **本棚・お気に入り・履歴** — よく見るフォルダや書庫を登録してすぐアクセス
- **キー・マウス割り当て** — キーボード、マウスボタン、ホイール、F13～F24、メディアキーを自由にカスタマイズ可能
- **多言語対応** — 日本語・英語・中国語（簡体/繁体）・韓国語・スペイン語・ポルトガル語・フランス語・ドイツ語・ロシア語・ベトナム語・タイ語

## ダウンロード

### winget（推奨）

```
winget install megamega39.karikari
```

### 手動ダウンロード

[最新リリース](https://github.com/megamega39/karikari/releases/latest)から入手できます。

| ファイル | 説明 |
|---------|------|
| `karikari-x.x.x-setup.exe` | インストーラー版 |
| `karikari-x.x.x-portable.zip` | ポータブル版（zip を**すべて展開**してから、中の `karikari.exe` を起動） |

## 対応フォーマット

| 種類 | フォーマット |
|------|------------|
| 画像 | JPEG, PNG, BMP, GIF, WebP, AVIF, TIFF, ICO |
| 動画 | MP4, MKV, AVI, MOV, WMV, WebM, FLV, M4V, TS, MPG |
| 音声 | MP3, WAV, OGG, FLAC, M4A, AAC, WMA, Opus |
| 書庫 | ZIP, 7z, RAR (v4/v5), CBZ, CBR, CB7, PDF |

## 操作方法

| キー | 動作 |
|------|------|
| `←` `→` | 前 / 次のページ |
| `↑` `↓` | 前 / 次の書庫 |
| `Home` `End` | 最初 / 最後のページ |
| `Alt+←` `Alt+→` | 戻る / 進む |
| `Alt+↑` | 親フォルダへ |
| `W` | ウィンドウに合わせる |
| `1` `2` `3` | 単独 / 見開き / 自動 |
| `B` | 綴じ方向切替 |
| `F11` | 全画面 |
| `ホイール` | 前 / 次のページ |
| `サイドボタン` | 戻る / 進む |
| `ダブルクリック` | 全画面 |
| `Ctrl+ホイール` | ズーム |
| `Space` | 再生 / 一時停止 |
| `Ctrl+C` | 画像コピー |
| `Ctrl+R` | 回転 |

キーとマウス操作は設定から変更できます（左/右クリックは修飾キー併用時のみ）。多ボタンマウスは、付属ソフトで F13～F24 などを割り当てると使えます。

## 動作環境

- Windows 10 以降

## 更新の確認

起動時に GitHub へ更新を確認します（1日1回程度。設定で止められます）。取得するのは最新版の情報だけです。

## ライセンス

[GPL-3.0](LICENSE)

---

# karikari (English)

An image, video, and audio viewer for Windows. Navigate folders and archives intuitively with the tree view, and browse images and videos seamlessly.

![karikari screenshot](sample.png)

## Features

- **Archive support** — Open CBZ / CBR / ZIP / RAR / 7z directly in spread view. Right-to-left and left-to-right binding
- **Folder tree** — Browse folders freely with the tree view on the left, just like a file explorer
- **Image viewer** — Supports JPEG, PNG, WebP, AVIF, animated GIF, TIFF and more. Animated GIF and WebP playback included
- **Video & audio player** — Play MP4, MKV, WebM videos and MP3, FLAC, WAV audio inline. Speed control, loop, and volume adjustment
- **Fast rendering** — GPU-accelerated drawing with Direct2D for smooth display of large images
- **Prefetch** — Background preloading of upcoming pages for instant page turns
- **Bookshelf, favorites & history** — Pin frequently visited folders and archives for quick access
- **Custom keybindings** — Fully configurable keyboard shortcuts
- **Multilingual** — Japanese, English, Chinese (Simplified/Traditional), Korean, Spanish, Portuguese, French, German, Russian, Vietnamese, and Thai

## Download

Download from the [latest release](https://github.com/megamega39/karikari/releases/latest).

| File | Description |
|------|-------------|
| `karikari-x.x.x-setup.exe` | Installer |
| `karikari-x.x.x-portable.zip` | Portable (**extract the whole zip**, then run `karikari.exe`) |

## Supported Formats

| Type | Formats |
|------|---------|
| Image | JPEG, PNG, BMP, GIF, WebP, AVIF, TIFF, ICO |
| Video | MP4, MKV, AVI, MOV, WMV, WebM, FLV, M4V, TS, MPG |
| Audio | MP3, WAV, OGG, FLAC, M4A, AAC, WMA, Opus |
| Archive | ZIP, 7z, RAR (v4/v5), CBZ, CBR, CB7, PDF |

## Keyboard Shortcuts

| Key | Action |
|-----|--------|
| `←` `→` | Previous / next page |
| `↑` `↓` | Previous / next archive |
| `Home` `End` | First / last page |
| `Alt+←` `Alt+→` | Back / forward |
| `Alt+↑` | Go to parent folder |
| `W` | Fit to window |
| `1` `2` `3` | Single / spread / auto |
| `B` | Toggle binding direction |
| `F11` | Fullscreen |
| `Ctrl+Wheel` | Zoom |
| `Space` | Play / pause |
| `Ctrl+C` | Copy image |
| `Ctrl+R` | Rotate |

All keybindings can be customized in settings.

## System Requirements

- Windows 10 or later

## Update check

karikari checks GitHub for updates at startup (about once a day; can be turned off in Settings). It only downloads information about the latest release.

## License

[GPL-3.0](LICENSE)
