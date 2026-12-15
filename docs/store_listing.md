# Microsoft Store 申請メモ

Partner Center の申請画面に入れる内容の下書き。パッケージは `scripts/make_msix.ps1` で作る `dist/karikari-<版>.msix`。

## 製品 ID（Partner Center）

| 項目 | 値 |
|---|---|
| Package/Identity/Name | shimao.karikari |
| Package/Identity/Publisher | CN=F9DD21A7-EDB5-4A7D-8C00-020161DBF1EA |
| PublisherDisplayName | shimao |
| Store ID | 9NDFLN883VJJ |

## 価格と配布

- 価格: 無料
- プライバシーポリシーの URL: https://github.com/megamega39/karikari/blob/main/PRIVACY.md
- Web サイト: https://github.com/megamega39/karikari
- サポートの連絡先: https://github.com/megamega39/karikari/issues

## 制限付きの機能（runFullTrust）の理由

> karikari is a classic Win32 desktop application (C++ / Win32 API / Direct2D) packaged as MSIX. It needs runFullTrust to run as a desktop app: it browses the user's folders and drives in a tree view, opens files and archives anywhere on the PC chosen by the user, and uses bundled native libraries (7z.dll for archives, libmpv for video playback).

## ストアの説明（日本語）

**短い説明**
フォルダや書庫をツリーで行き来しながら、画像・漫画・動画をサクサク見られるビューアです。

**説明**
karikari は、Windows 向けの画像・動画・音声ビューアです。左のツリーでフォルダや書庫を行き来し、右の画面で画像や動画をすぐに表示します。

- 書庫・PDF を1冊の本として開き、見開きで表示（ZIP / CBZ / RAR / CBR / 7z / CB7 / TAR / CBT / LZH / PDF）。右綴じ・左綴じに対応
- フォルダや本棚を開くと、中身を表紙で並べて表示。書庫を開くと、まず中のページをサムネイルで表示
- マウスジェスチャー（右ボタンを押したまま動かす）で、戻る・進む・前後の書庫をその場で操作
- 画像の端のクリックでページ送り（左右でページ、上下で前後の書庫、上の角で最初・最後のページ）
- JPEG、PNG、WebP、AVIF、GIF アニメ、TIFF、JPEG XL、HEIC などに対応
- MP4、MKV、WebM などの動画や、MP3、FLAC などの音声をそのまま再生
- Direct2D による GPU 描画と先読みで、大きな画像もページ送りも速い
- ダークモード、本棚・お気に入り・履歴、キーとマウスとジェスチャーの割り当て、12言語に対応

**主な機能**（1行ずつ入れる欄）
- 書庫・PDF を見開きで読める
- フォルダの中身を表紙で並べて表示
- 画像・動画・音声をひとつのアプリで
- GPU 描画と先読みで速い表示
- ダークモードと12言語に対応

**検索語**: 画像ビューア, 漫画, コミック, 書庫, 動画

## Store description (English)

**Short description**
A fast viewer for images, comics, and videos. Browse folders and archives in a tree and see them right away.

**Description**
karikari is an image, video, and audio viewer for Windows. Browse folders and archives in the tree on the left, and see images and videos instantly on the right.

- Open archives and PDFs as a book in spread view (ZIP / CBZ / RAR / CBR / 7z / CB7 / TAR / CBT / LZH / PDF), right-to-left or left-to-right
- Open a folder or a bookshelf and its contents appear as covers. Opening an archive first shows its pages as thumbnails
- Mouse gestures (hold the right button and move) for back, forward, and the previous / next archive
- Click the image edges to turn pages (left / right: pages, top / bottom: previous / next archive, top corners: first / last page)
- JPEG, PNG, WebP, AVIF, animated GIF, TIFF, JPEG XL, HEIC and more
- Play MP4, MKV, WebM videos and MP3, FLAC audio inline
- GPU rendering with Direct2D and prefetching for fast page turns
- Dark mode, bookshelf / favorites / history, custom keys, mouse and gestures, 12 languages

**Product features**
- Read archives and PDFs in spread view
- See folder contents as covers
- Images, video, and audio in one app
- Fast GPU rendering with prefetching
- Dark mode and 12 languages

**Search terms**: image viewer, manga, comic, archive, video

## スクリーンショット

README の4枚（`sample.png`、`sample_ja.png`、`sample_folder.png`、`sample_folder_ja.png`、1440x880 ほど）をそのまま使える。日本語の欄に `_ja`、英語の欄にもう一方。

## 年齢区分

IARC の質問にはすべて「いいえ」（暴力・性的表現・ユーザー同士のやり取り・課金・位置情報などは無い）。ファイルを表示するだけのアプリ。
