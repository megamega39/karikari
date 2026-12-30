# karikari - Image & Video Viewer

日本語の説明は[下にあります](#japanese)。

An image, video, and audio viewer for Windows. Navigate folders and archives intuitively with the tree view, and browse images and videos seamlessly.

![karikari screenshot](sample.png)

<sub>Screenshot artwork: Utagawa Hiroshige, *One Hundred Famous Views of Edo* (public domain, via Wikimedia Commons)</sub>

## Features

- **Archive & PDF support** — Open CBZ / CBR / ZIP / RAR / 7z / LZH / TAR.GZ / PDF / EPUB (image-based) as a book in spread view. Right-to-left and left-to-right binding. Archives that contain other archives open like folders. After you open an archive, the folders and archives inside it also appear below it in the tree
- **Folder tree** — Browse folders freely with the tree view on the left, just like a file explorer
- **NAS & network** — Open "Network" below the drives in the tree to browse the shared folders of NAS devices and other PCs on your network. If yours is not found, add it by name or IP address. When a password is needed, Windows asks for it; it is not saved in karikari's settings
- **Cover view** — Open a folder or a bookshelf and its contents appear as covers on the right. The star screen and the history screen show covers too. Archives show their first page, and folders show their first image. Covers are kept on disk, so they appear right away next time
- **Archive thumbnails** — Opening an archive first shows its pages as thumbnails. Change the thumbnail size with Ctrl+Wheel or by scrolling while pressing the wheel
- **Mouse gestures** — Hold the right button and move to go back, forward, up, to the previous / next archive, or to the first / last page. Gestures can be changed, and the left button can be used too
- **Screen clicks** — Left-click areas of the image to operate. The image is split into 13 areas (5 across in the top and bottom rows, 3 in the middle row), and each area other than the center can have its own action (in the center, double-click toggles fullscreen). Turn on "More areas" on the "Screen clicks" tab to make it 20 areas around the edges (7 across in the top and bottom rows, and the left and right columns split into 3). "Size of the click areas" on the "Screen clicks" tab of the settings makes the left/right and top/bottom areas narrower (5 to 25%, default 19; a picture shows the size). On by default (toggle it with the cursor button on the viewer toolbar). By default: left / right turn pages (left goes forward, as in manga; this can be switched in Settings), the top-left / top-right corners jump to the last / first page, the top and bottom centers move to the previous / next archive or folder, the inner top areas switch to "Image only" (simple mode + hidden sidebar in one click) and go up to the parent folder, and the bottom row opens the bookshelf, history, thumbnail list and stars
- **Page gauge** — Move the cursor to the bottom of the viewer to show a gauge. Click or drag to jump to a page, with a small preview of that page (can be turned off in Settings). It can also stay visible all the time as a thin strip below the image, without covering it
- **Hidden cursor** — The cursor disappears when the mouse is not moved over the image for 3 seconds, and comes back when you move it (can be turned off in Settings)
- **Auto page turn** — Start or stop with the play button on the viewer toolbar or the A key; right-click the button to choose the interval or turn on Shuffle (a random page from the current folder or archive each time). At the end of a book it follows "Loop at edges"
- **Image correction** — Make faint lines darker, remove yellowing, brighten dark scans, or sharpen blurry pages while you read. Start from a preset and fine-tune brightness, contrast, gamma, levels, tone curves, color and sharpness. Press E to open it. Settings can be shared by all books or kept for one book, and the original files are never changed
- **AI enhancement** — Images shown larger than their original size can be redrawn at twice the size by waifu2x, an upscaling AI made for manga and illustrations, for crisper lines and text and less JPEG noise. It runs on your PC's GPU, never sends images anywhere, and never changes the original files. Off by default (turn it on in the "Performance" tab of Settings). It needs a GPU that supports Vulkan and does not affect videos, animated images or PDFs
- **Touch** — Pinch to zoom, swipe sideways to turn pages, and drag to move a zoomed image
- **Image viewer** — Supports JPEG, PNG, WebP, AVIF, animated GIF, TIFF, SVG, PSD and more. Animated GIF, WebP and PNG (APNG) playback included. Rotation is kept while you turn pages in the same book or folder (can be turned off in Settings)
- **Video & audio player** — Play MP4, MKV, WebM videos and MP3, FLAC, WAV audio inline. Speed control and volume adjustment. The repeat button switches between off, repeat one file, and continue with the next video or audio file in the same folder or archive
- **Fast rendering** — GPU-accelerated drawing with Direct2D for smooth display of large images
- **Zoom** — Zoom with Ctrl+Wheel or by scrolling while pressing the wheel. Optionally keep the zoom when changing pages. PDFs stay sharp when zoomed
- **Dark mode** — Switch between light and dark themes
- **Prefetch** — Background preloading of upcoming pages for instant page turns
- **Bookshelf, favorites & history** — Pin frequently visited folders and archives for quick access. A shelf made with "Add Folder as Shelf" follows the folder as its contents change
- **Star ratings** — Point at the five stars on the viewer toolbar and click to rate a book or image from 1 to 5. The star screen shows them like a bookshelf, with one shelf for each number of stars. Click the same number again to clear it. Can be turned off in Settings
- **Filters** — Type part of a name to narrow down the folder tree, the bookshelf, the file list or the history
- **Deep filter** — Press the magnifier button to the right of the tree filter box (Ctrl+Shift+F) and the box searches deeply: type part of a name and press Enter to go through every folder below the folder selected in the tree (not inside archives). The tree then shows only the folders, archives, images and videos that match, in bold. Click a row to open it. "Search in this folder…" on a folder's right-click menu searches from that folder. Clear the box or press Esc to get the tree back
- **List & grid view** — Switch the file list between a list and thumbnails. Change the thumbnail size with Ctrl+Wheel over the list. Hover preview shows an image or archive when you point at it
- **Simple mode & fullscreen** — Hide the bars to give the image more room. A small toolbar above the tree keeps back / forward / up, the bookshelf, history, stars and settings at hand. Hide the sidebar too ("Image only") and even that small toolbar goes away, leaving just the title bar and the image; move the cursor to the top of the window to bring it back over the image (can be turned off in Settings). Or go fullscreen. The viewer toolbar can also be set to appear only when the cursor is over it, so the image fills the whole right pane. The buttons in the top row can be made smaller (50–100%) on the "Display" tab of Settings
- **Hide only what you don't need** — Three buttons in the top bar hide the whole sidebar, only the file list (the tree then fills the sidebar), or only the viewer toolbar. Press again to bring it back
- **Detach the viewer** — The button at the right end of the viewer toolbar moves the viewer into its own window, so the tree and file list stay in the main window — handy with two monitors. Close that window to put the viewer back. Each window can be minimized on its own. Its position is remembered, fullscreen applies to that window only, and its toolbar appears only when the cursor is at the top (it can be set to stay visible)
- **File operations** — Rename (F2), delete to the Recycle Bin, copy the path, and show in Explorer
- **Drag & drop** — Drop a file, folder or archive on the window to open it
- **Customizable toolbars** — Choose which buttons appear in the top bar and the viewer toolbar, and drag them into the order you like, to either side. Start from "Change the buttons at the top of the screen" on the "Display" tab of Settings
- **Custom keybindings** — Freely assign keys, mouse buttons, the wheel, F13–F24 and media keys
- **Multilingual** — Japanese, English, Chinese (Simplified/Traditional), Korean, Spanish, Portuguese, French, German, Russian, Vietnamese, and Thai

![Cover view](sample_folder.png)

<sub>Artwork: Utagawa Hiroshige, *One Hundred Famous Views of Edo* and *Fifty-three Stations of the Tokaido*; Katsushika Hokusai, *Thirty-six Views of Mount Fuji* (public domain, via Wikimedia Commons)</sub>

![Simple mode](sample_simple.png)

<sub>Simple mode. Artwork: Utagawa Hiroshige, *One Hundred Famous Views of Edo* (public domain, via Wikimedia Commons)</sub>

## Download

### winget (recommended)

```
winget install megamega39.karikari
```

### Manual download

Download from the [latest release](https://github.com/megamega39/karikari/releases/latest).

| File | Description |
|------|-------------|
| `karikari-x.x.x-setup.exe` | Installer |
| `karikari-x.x.x-portable.zip` | Portable (**extract the whole zip**, then run `karikari.exe`) |

## Supported Formats

| Type | Formats |
|------|---------|
| Image | JPEG (.jpg .jpeg .jpe .jif .jfif), PNG (including animated APNG), BMP (.bmp .dib), GIF, WebP, AVIF, TIFF, ICO, SVG, PSD/PSB (the merged image), JPEG XL\*, HEIC/HEIF\* |
| Video | MP4, MKV, AVI, MOV, WMV, WebM, FLV, M4V, TS, M2TS, MPG, MPEG, 3GP |
| Audio | MP3, WAV, OGG, FLAC, M4A, AAC, WMA, Opus |
| Archive | ZIP, 7z, RAR (v4/v5), TAR, TAR.GZ / TGZ, TAR.BZ2 / TBZ2, TAR.XZ / TXZ, LZH, CBZ, CBR, CB7, CBT, PDF, EPUB (images only) |

\* JPEG XL and HEIC/HEIF need the matching Windows image extension (JPEG XL is built into recent Windows 11; HEIC needs "HEIF Image Extensions").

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
| `Wheel` | Previous / next page |
| `Side buttons` | Back / forward |
| `Double-click` | Fullscreen |
| `Ctrl+Wheel` | Zoom |
| `Scroll while pressing the wheel` | Zoom |
| `Pinch` (touch screen) | Zoom |
| `Swipe sideways` (touch screen) | Previous / next page (moves the image when zoomed) |
| `Space` | Play / pause |
| `Ctrl+C` | Copy image |
| `Ctrl+R` | Rotate |
| `Ctrl+Shift+R` | Rotate counterclockwise |
| `Ctrl+Shift+F` | Deep filter (search subfolders) |
| `Ctrl+0` | Reset zoom |
| `Ctrl+1` – `Ctrl+5` | Rate 1 to 5 stars (again to clear) |
| `F2` | Rename |
| `Delete` | Delete (to the Recycle Bin) |
| `F5` | Refresh |
| `Esc` | Exit fullscreen |
| `C` | Bookshelf |
| `H` | History |
| `G` | Grid view |
| `P` | Hover preview |
| `X` | Simple mode |
| `Ctrl+O` | Open a file |
| `F1` | Help |

Keys and mouse actions can be changed in Settings (left/right click only with a modifier key). For mice with extra buttons, assign F13–F24 or similar in the mouse software.

### Mouse gestures

Over the viewer and the thumbnail list on the right, hold the right button, move, and release. Press Esc or left-click while drawing to cancel.

| Gesture | Action |
|---|---|
| ← | Back |
| → | Forward |
| ↑ | Previous archive (same as the ↑ key) |
| ↓ | Next archive (same as the ↓ key) |
| ↑↓ | Up (back to the thumbnails when viewing a page) |
| ↓← | Last page |
| ↓→ | First page |

Add, change or remove gestures in the "Mouse gestures" tab of Settings (draw them or use the arrow buttons). The same tab lets you draw with the left button in the viewer (when a zoomed image can be dragged, the left button still moves the image), choose the trail color (red by default), and turn the right-click menu of the right pane (viewer and thumbnail list) back on — it is off by default.

## System Requirements

- Windows 10 or later

## Update check

karikari checks GitHub for updates at startup (about once a day; can be turned off in Settings). It only downloads information about the latest release.

## Third-party software

karikari includes the following libraries. Thank you to their authors.

| Library | Used for | License |
|---|---|---|
| [7-Zip](https://www.7-zip.org/) (7z.dll) | Archives | GNU LGPL (with the unRAR restriction) |
| [mpv](https://mpv.io/) (libmpv) | Video and audio | GNU GPL (the bundled build includes x264, x265, Rubber Band and others) |
| [libwebp](https://chromium.googlesource.com/webm/libwebp) | Animated WebP | BSD 3-Clause |
| [waifu2x](https://github.com/nagadomi/waifu2x) / [waifu2x-ncnn-vulkan](https://github.com/nihui/waifu2x-ncnn-vulkan) | AI enhancement | MIT |
| [ncnn](https://github.com/Tencent/ncnn) | AI enhancement | BSD 3-Clause ([full license texts](ai/LICENSE.txt)) |
| [lunasvg](https://github.com/sammycage/lunasvg) / [plutovg](https://github.com/sammycage/plutovg) | SVG | MIT |

## License

[GPL-3.0](LICENSE)

---

<a id="japanese"></a>

# karikari - 画像・動画ビューア

Windows 向けの画像・動画・音声ビューア。ツリービューでフォルダや書庫を直感的に操作しながら、画像や動画をサクサク閲覧できます。

![karikari スクリーンショット](sample_ja.png)

<sub>画面の絵: 歌川広重「名所江戸百景」（パブリックドメイン、Wikimedia Commons より）</sub>

## 特徴

- **書庫・PDF 対応** — CBZ / CBR / ZIP / RAR / 7z / LZH / TAR.GZ / PDF / EPUB（画像の物）を1冊の本として開き、見開き表示。右綴じ・左綴じ切替対応。書庫の中に書庫がある時は、フォルダのように中へ入れる。開いた書庫の中のフォルダや書庫は、ツリーのその書庫の下にも並ぶ
- **フォルダツリー** — 左側のツリービューでフォルダを自由に行き来。エクスプローラー感覚でファイルを探せる
- **NAS・ネットワーク** — ツリーのドライブの下の「ネットワーク」から、NAS やほかのパソコンの共有フォルダをたどって開ける。見つからない時は、名前か IP アドレスで追加できる。パスワードが要る時は Windows の画面で聞き、karikari の設定には保存しない
- **表紙の並び** — フォルダや本棚を開くと、右に中身が表紙で並ぶ。★画面と履歴画面でも表紙が並ぶ。書庫は1ページ目、フォルダは中の1枚目の画像で表示。表紙はディスクに残すので、次からはすぐ出る
- **書庫のサムネイル一覧** — 書庫を開くと、まず中のページがサムネイルで並ぶ。Ctrl+ホイールか、ホイールを押し込みながら回して大きさを変えられる
- **マウスジェスチャー** — 右ボタンを押したまま動かして、戻る・進む・上へ・前後の書庫・最初と最後のページ。割り当ては変えられ、左ボタンでも描ける
- **画面クリック操作** — 画像の場所を左クリックして操作。画像を 13 か所（上下の段は横 5 つ、真ん中の段は 3 つ）に分け、真ん中以外の場所ごとに操作を選べる（真ん中はダブルクリックで全画面）。「画面クリック操作」タブの「場所を増やす」をオンにすると、周りが 20 か所（上下の段は横 7 つ、左右の列は縦 3 つずつ）になる。設定の「画面クリック操作」タブの「操作する場所の広さ」で、左右と上下の操作する場所をまとめて狭くできる（5〜25%、初期値 19。横の図で広さが分かる）。初めからオン（ビューアーのツールバーのカーソルのボタンで切り替え）。既定は、左右でページ（漫画と同じく左が次。設定で逆にできる）、上の左端・右端で最後・最初のページ、上下の真ん中で前後の書庫・フォルダ、上の内側で「画像だけ表示」（シンプルモードとサイドバーを隠すを 1 回で切り替え）と親フォルダへ、下の段で本棚・履歴・サムネイル一覧・★
- **ページゲージ** — ビューアーの下にカーソルを寄せると帯が出る。押すかドラッグでそのページへ飛べ、ページの小さな絵も出る（設定で切れる）。画像と重ならない細い帯として、常に出しておくこともできる
- **カーソルを隠す** — 画像の上でマウスを 3 秒動かさないでいるとカーソルが消え、動かすと戻る（設定で切れる）
- **自動ページ送り** — ビューアーのツールバーの再生のボタンか A キーで始める・止める。ボタンの右クリックで間隔を選べ、シャッフル（今のフォルダ・書庫の中からランダムに表示）もオンにできる。本の最後では「端でループする」に従う
- **画像の補正** — 読みながら、薄い線を濃く、黄ばんだ紙を白く、暗いスキャンを明るく、ぼやけたページをくっきりに。プリセットから選び、明るさ・コントラスト・ガンマ・黒と白の基準・トーンカーブ・色・シャープを細かく調整できる。E キーで開く。全部の本に共通か、本ごとの設定かを選べ、元のファイルは変えない
- **AI で高画質に** — 元の大きさより大きく表示している画像を、漫画やイラスト向けの画像拡大 AI「waifu2x」が縦横 2 倍に描き直し、線や文字をくっきりさせて JPEG のざらつきを取る。PC の GPU で処理し、画像を外へ送らず、元のファイルも変えない。初めはオフ（設定の「パフォーマンス」タブでオン）。Vulkan に対応した GPU が必要。動画・動く画像・PDF には効かない
- **タッチ操作** — ピンチで拡大・縮小、横に払ってページ、拡大中はドラッグで画像を動かす
- **画像ビューア** — JPEG, PNG, WebP, AVIF, GIF アニメーション, TIFF, SVG, PSD など主要フォーマットに対応。GIF・WebP・PNG（APNG）のアニメーション再生にも対応。回転は、同じ本・フォルダの中ではページを替えても保つ（設定で切れる）
- **動画・音声プレイヤー** — MP4, MKV, WebM などの動画や MP3, FLAC, WAV などの音声もそのまま再生。速度変更・音量調節付き。くり返しボタンで、なし・1 本を繰り返す・同じフォルダや書庫の次の動画・音声を続けて再生、を切り替え
- **高速描画** — Direct2D によるGPU描画で大きな画像もなめらかに表示
- **拡大表示** — Ctrl+ホイールか、ホイールを押し込みながら回して拡大。ページを替えても拡大率を保つ設定も。PDF は拡大しても文字がくっきり
- **ダークモード** — ライトとダークを切り替え
- **先読み** — 次のページをバックグラウンドで先読み。ページ送りで待たされない
- **本棚・お気に入り・履歴** — よく見るフォルダや書庫を登録してすぐアクセス。「フォルダを本棚として追加」で作った棚は、元のフォルダの中身の変化に合わせて増減する
- **5 段階の星評価** — ビューアーツールバーの 5 つの星に乗せてクリックするだけで、本や画像に ★1〜5 を付けられる。付けた物は★画面に、本棚と同じ形で星の数ごとに並ぶ。同じ数をもう一度押すと外れる。設定で切れる
- **絞り込み** — 名前の一部を打つと、フォルダツリー・本棚・ファイル一覧・履歴を絞り込める
- **深い絞り込み** — ツリーの絞り込み欄の右の虫めがねのボタン（Ctrl+Shift+F）を押すと、絞り込み欄が深く探すようになる。名前の一部を入れて Enter を押すと、ツリーで選んでいるフォルダから下を全部たどる（書庫の中は探さない）。ツリーは一致したフォルダ・書庫・画像・動画だけの形になり、一致した物は太字。行を押すと開く。フォルダの右クリックの「このフォルダ以下を検索…」でも、そのフォルダから探せる。欄を空にするか Esc で元のツリーに戻る
- **リスト・グリッド表示** — ファイル一覧をリストとサムネイルで切り替え。サムネイルの大きさは、一覧の上で Ctrl+ホイールで変えられる。ホバープレビューで、マウスを乗せた画像や書庫の中身をその場で表示
- **シンプルモード・全画面** — バーを隠して画像を広く。ツリーの上の小さなツールバーで、戻る・進む・上へ、本棚・履歴・★・設定はそのまま押せる。サイドバーも隠す（「画像だけ表示」）と、その小さなツールバーも隠れてタイトルバーと画像だけになり、窓の一番上にカーソルを寄せると画像の上に出る（設定で切れる）。全画面でも見られる。ビューアーのツールバーを、カーソルを合わせた時だけ出して画像を右の画面いっぱいにする設定も。一番上の列のボタンは、設定の「表示」タブで小さくできる（50〜100%）
- **要らない所だけ隠す** — 一番上の列の 3 つのボタンで、サイドバー全体・ファイル一覧だけ（ツリーが下まで広がる）・ビューアーのツールバーだけを隠せる。もう一度押すと戻る
- **ビューアーの切り離し** — ビューアーツールバーの右端のボタンで、ビューアーを別のウィンドウに出せる。メインのウィンドウにはツリーとファイル一覧が残るので、2 画面で使う時に便利。切り離したウィンドウを閉じると元に戻る。最小化は別々にできる。位置は覚えていて、全画面はそのウィンドウだけ。ツールバーは一番上にカーソルを寄せた時だけ出る（常に出す設定も）
- **ファイル操作** — 名前の変更（F2）、ごみ箱への削除、パスのコピー、エクスプローラーで表示
- **ドラッグ＆ドロップ** — ファイル・フォルダ・書庫をウィンドウに落とすと開く
- **ツールバーの編集** — 一番上の列とビューアーのツールバーのボタンを、出す・隠す、ドラッグで並べ替え（左右の端もまたげる）。設定の「表示」タブの「画面の上に並ぶボタンを変える」から始める
- **キー・マウス割り当て** — キーボード、マウスボタン、ホイール、F13～F24、メディアキーを自由にカスタマイズ可能
- **多言語対応** — 日本語・英語・中国語（簡体/繁体）・韓国語・スペイン語・ポルトガル語・フランス語・ドイツ語・ロシア語・ベトナム語・タイ語

![表紙の並び](sample_folder_ja.png)

<sub>絵: 歌川広重「名所江戸百景」「東海道五拾三次」、葛飾北斎「冨嶽三十六景」（パブリックドメイン、Wikimedia Commons より）</sub>

![シンプルモード](sample_simple_ja.png)

<sub>シンプルモード。絵: 歌川広重「名所江戸百景」（パブリックドメイン、Wikimedia Commons より）</sub>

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
| 画像 | JPEG（.jpg .jpeg .jpe .jif .jfif）, PNG（動く APNG も）, BMP（.bmp .dib）, GIF, WebP, AVIF, TIFF, ICO, SVG, PSD/PSB（完成した 1 枚の絵）, JPEG XL\*, HEIC/HEIF\* |
| 動画 | MP4, MKV, AVI, MOV, WMV, WebM, FLV, M4V, TS, M2TS, MPG, MPEG, 3GP |
| 音声 | MP3, WAV, OGG, FLAC, M4A, AAC, WMA, Opus |
| 書庫 | ZIP, 7z, RAR (v4/v5), TAR, TAR.GZ / TGZ, TAR.BZ2 / TBZ2, TAR.XZ / TXZ, LZH, CBZ, CBR, CB7, CBT, PDF, EPUB（画像のみ） |

\* JPEG XL と HEIC/HEIF は Windows の画像拡張機能が必要です（JPEG XL は新しい Windows 11 に標準、HEIC は「HEIF 画像拡張機能」）。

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
| `ホイールを押し込みながら回す` | ズーム |
| `ピンチ`（タッチ画面） | ズーム |
| `横に払う`（タッチ画面） | 前 / 次のページ（拡大中は画像を動かす） |
| `Space` | 再生 / 一時停止 |
| `Ctrl+C` | 画像コピー |
| `Ctrl+R` | 回転 |
| `Ctrl+Shift+R` | 反時計回りに回転 |
| `Ctrl+Shift+F` | 深い絞り込み（下の階層まで探す） |
| `Ctrl+0` | ズームを戻す |
| `Ctrl+1` 〜 `Ctrl+5` | ★1〜5 を付ける（もう一度で外す） |
| `F2` | 名前の変更 |
| `Delete` | 削除（ごみ箱へ） |
| `F5` | 更新 |
| `Esc` | 全画面を解除 |
| `C` | 本棚 |
| `H` | 履歴 |
| `G` | グリッド表示 |
| `P` | ホバープレビュー |
| `X` | シンプルモード |
| `Ctrl+O` | ファイルを開く |
| `F1` | ヘルプ |

### マウスジェスチャー

ビューアーと右のサムネイル一覧の上で、右ボタンを押したまま動かして離すと操作できます。途中で左クリックか Esc を押すと取り消せます。

| ジェスチャー | 動作 |
|---|---|
| ← | 戻る |
| → | 進む |
| ↑ | 前の書庫（↑キーと同じ） |
| ↓ | 次の書庫（↓キーと同じ） |
| ↑↓ | 上へ（ページを見ていれば一覧へ） |
| ↓← | 最後のページ |
| ↓→ | 最初のページ |

ジェスチャーは設定の「マウスジェスチャー」タブで追加・変更・削除できます（描いて入れるか、矢印のボタンで入れる）。キー割り当ての入力待ちで右ボタンを押したまま動かしても登録できます。使わない時は同じタブで外せます。同じタブの「ジェスチャーのボタン」で左ボタンを選ぶと、ビューアーの上では左ボタンを押したまま動かしても描けます（画像を拡大していて左ドラッグで動かせる時は、今まで通り画像が動きます）。軌跡の線の色も同じタブで選べます（初期は赤）。右の画面（ビューアーと右のサムネイル一覧）の右クリックメニューは初期では出しません。同じタブの「右の画面（ビューアーと一覧）で右クリックメニューを出す」で出せます。

キーとマウス操作は設定から変更できます（左/右クリックは修飾キー併用時のみ）。多ボタンマウスは、付属ソフトで F13～F24 などを割り当てると使えます。

## 動作環境

- Windows 10 以降

## 更新の確認

起動時に GitHub へ更新を確認します（1日1回程度。設定で止められます）。取得するのは最新版の情報だけです。

## 使っているライブラリ

karikari には次のライブラリが入っています。作者の皆さんに感謝します。

| ライブラリ | 使い道 | ライセンス |
|---|---|---|
| [7-Zip](https://www.7-zip.org/)（7z.dll） | 書庫 | GNU LGPL（unRAR の制限付き） |
| [mpv](https://mpv.io/)（libmpv） | 動画・音声 | GNU GPL（同梱のビルドは x264・x265・Rubber Band などを含むため） |
| [libwebp](https://chromium.googlesource.com/webm/libwebp) | 動く WebP | BSD 3-Clause |
| [waifu2x](https://github.com/nagadomi/waifu2x) / [waifu2x-ncnn-vulkan](https://github.com/nihui/waifu2x-ncnn-vulkan) | AI で高画質に | MIT |
| [ncnn](https://github.com/Tencent/ncnn) | AI で高画質に | BSD 3-Clause（[ライセンスの全文](ai/LICENSE.txt)） |
| [lunasvg](https://github.com/sammycage/lunasvg) / [plutovg](https://github.com/sammycage/plutovg) | SVG | MIT |

## ライセンス

[GPL-3.0](LICENSE)
