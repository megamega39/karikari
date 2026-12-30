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

- 書庫・PDF を1冊の本として開き、見開きで表示（ZIP / CBZ / RAR / CBR / 7z / CB7 / TAR / CBT / TAR.GZ など / LZH / PDF / 画像の EPUB）。右綴じ・左綴じに対応
- フォルダや本棚を開くと、中身を表紙で並べて表示。書庫を開くと、まず中のページをサムネイルで表示
- マウスジェスチャー（右ボタンを押したまま動かす）で、戻る・進む・前後の書庫をその場で操作
- 画面クリック操作: 画像を 13 か所に分け、場所ごとに操作を割り当て（左右でページ、上下の真ん中で前後の書庫、下の段に本棚・履歴・サムネイル一覧・★など）。設定で周りを 20 か所に増やしたり、操作する場所を狭くしたりできる
- NAS やほかのパソコンの共有フォルダも、ツリーの「ネットワーク」から開ける
- 5 段階の星評価: 本や画像に ★1〜5 を付け、★画面で星の数ごとに見返せる
- ビューアーを別のウィンドウに切り離して、2 画面で使える
- ツールバーのボタンを選ぶ・並べ替える
- 自動ページ送り（間隔 1〜60 秒、シャッフルも）
- 画像の補正: 薄い線・黄ばんだ紙・暗いスキャンを見やすくする。明るさ・トーンカーブ・シャープなどの細かい調整と、本ごとの設定も
- 深い絞り込み: ツリーで選んだフォルダから下を全部探し、名前が一致したフォルダ・書庫・画像・動画だけを表示
- ビューアーの下にカーソルを寄せるとページゲージ（ページの小さな絵付き）。タッチ操作にも対応
- JPEG、PNG（動く APNG も）、WebP、AVIF、GIF アニメ、TIFF、SVG、PSD、JPEG XL、HEIC などに対応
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

- Open archives and PDFs as a book in spread view (ZIP / CBZ / RAR / CBR / 7z / CB7 / TAR / CBT / TAR.GZ and more / LZH / PDF / image-based EPUB), right-to-left or left-to-right
- Open a folder or a bookshelf and its contents appear as covers. Opening an archive first shows its pages as thumbnails
- Mouse gestures (hold the right button and move) for back, forward, and the previous / next archive
- Screen clicks: the image is split into 13 areas, each with its own action (left / right: pages, top / bottom centers: previous / next archive, bottom row: bookshelf, history, thumbnail list, stars and more). Settings can make it 20 areas around the edges or make the click areas narrower
- Open shared folders on a NAS or other PCs from "Network" in the tree
- Star ratings: rate books and images from 1 to 5 and look back at them by stars
- Detach the viewer into its own window for use with two monitors
- Choose and rearrange the toolbar buttons
- Auto page turn (every 1–60 seconds, with Shuffle)
- Image correction: improve faint lines, yellowed paper and dark scans, with detailed controls such as tone curves and sharpening, and separate settings per book
- Deep filter: search every folder below the one selected in the tree and show only the matching folders, archives, images and videos
- Move the cursor to the bottom of the viewer for a page gauge with page previews. Touch is supported too
- JPEG, PNG (including animated APNG), WebP, AVIF, animated GIF, TIFF, SVG, PSD, JPEG XL, HEIC and more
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

## このバージョンの最新情報（1.9.5。1.9.4 からの変更）

ストアに 1.9.4 が出ていなければ、前の版（1.9.2）からのまとめにする（1.9.4 の分はこのファイルの履歴にある）

**日本語**
- 拡大した画像を、漫画やイラスト向けの AI（waifu2x）で高画質に（初めはオフ。設定の「パフォーマンス」。PC の GPU で処理し、画像は外へ送りません）
- 動画・音声が終わったら、同じフォルダの次の動画・音声を続けて再生（再生バーのくり返しボタン）
- ファイル一覧だけ・右のツールバーだけを隠すボタン
- ページゲージを、画像と重ねずに常に表示できるように
- 画像の回転を、同じ本・フォルダの中では保つように
- 書庫の中のフォルダや書庫を、ツリーにも表示
- グリッド表示の大きさを Ctrl+ホイールで変えられるように
- アイコンのにじみを直しました

**English**
- Enhance enlarged images with waifu2x, an AI made for manga and illustrations (off at first; turn it on in the "Performance" tab of Settings; runs on your PC's GPU and never sends images anywhere)
- Continue with the next video or audio file in the same folder when one ends (repeat button on the playback bar)
- Buttons to hide only the file list or only the viewer toolbar
- The page gauge can stay visible without covering the image
- Image rotation is kept within the same book or folder
- Folders and archives inside an archive also appear in the tree
- Change the size of the grid view with Ctrl+Wheel
- Sharper icons

## スクリーンショット

README の画像（`sample.png`、`sample_folder.png`、`sample_simple.png` と、それぞれの `_ja`、1440x880）をそのまま使える。日本語の欄に `_ja`（ダーク）、英語の欄にもう一方（ライト）。2026-12-31 に 1.9.5 で撮り直した

## 年齢区分

IARC の質問にはすべて「いいえ」（暴力・性的表現・ユーザー同士のやり取り・課金・位置情報などは無い）。ファイルを表示するだけのアプリ。
