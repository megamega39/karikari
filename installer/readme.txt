karikari — 画像・漫画・動画ビューア
====================================

karikari は、Windows 向けの画像・動画・音声ビューアです。
左のツリーでフォルダや書庫を行き来しながら、右の画面で画像や動画をすぐに表示します。

■ 主な機能
・書庫・PDF を1冊の本として開き、見開きで表示
  （ZIP / CBZ / RAR / CBR / 7z / CB7 / TAR / CBT / TAR.GZ など / LZH / PDF / 画像の EPUB）。右綴じ・左綴じに対応
・フォルダや本棚を開くと、中身を表紙で並べて表示
・ツリーの「ネットワーク」から、NAS やほかのパソコンの共有フォルダを開ける
・マウスジェスチャー（右ボタンを押したまま動かす）で、戻る・進む・前後の書庫
・画面クリック操作: 画像を 13 か所に分け、場所ごとに操作を割り当て（初めからオン）。
  既定は左右でページ、上下の真ん中で前後の書庫、下の段に本棚・履歴・サムネイル一覧・★
・ビューアーの下にカーソルを寄せるとページゲージ（ページの小さな絵付き。常に出すことも）
・画像の上でマウスを動かさないでいると、カーソルを隠す（動かすと戻ります）
・自動ページ送り（間隔 1〜60 秒、シャッフルも）
・画像の補正（E キー。薄い線・黄ばみ・暗いスキャンを見やすく。元のファイルは変えません）
・拡大した画像を AI（waifu2x）で高画質に（初めはオフ。設定の「パフォーマンス」タブ）。
  この PC の GPU で処理し、画像を外へ送りません（Vulkan に対応した GPU が必要）
・深い絞り込み: ツリーで選んだフォルダから下を全部探す（Ctrl+Shift+F）
・ビューアーを別のウィンドウに切り離せる（2 画面で使う時に便利）
・サイドバー全体・ファイル一覧だけ・ツールバーだけを、上のボタンで隠せる
・ツールバーのボタンを選ぶ・並べ替える（設定の「表示」タブ）
・タッチ操作（ピンチで拡大・縮小、払ってページ、ドラッグで移動）
・JPEG、PNG（動く APNG も）、WebP、AVIF、GIF アニメ、TIFF、SVG、PSD、JPEG XL、HEIC などに対応
・MP4、MKV、WebM などの動画や、MP3、FLAC などの音声もそのまま再生。
  1 本の繰り返しも、次を続けて再生もできる
・Direct2D による GPU 描画と先読みで、大きな画像もページ送りも速い
・ダークモード、本棚・お気に入り・履歴・★、キーとマウスの割り当て、12言語
・5 段階の星評価（ツールバーの星をクリック）。付けた物は★画面に星の数ごとに並ぶ

■ 動作環境
・Windows 10 / 11（64bit）
・JPEG XL と HEIC/HEIF は、Windows の画像拡張機能が必要です
  （JPEG XL は新しい Windows 11 に標準、HEIC は「HEIF 画像拡張機能」）

■ 使い方
1. zip をすべて展開します（karikari.exe と DLL を離さないでください）
2. karikari フォルダの中の karikari.exe を起動します

  ← →            前 / 次のページ
  ↑ ↓            前 / 次の書庫
  Home / End      最初 / 最後のページ
  1 / 2 / 3       単独 / 見開き / 自動
  B               綴じ方向の切り替え
  F11             全画面
  右ボタンのドラッグ  マウスジェスチャー
  F1              ヘルプ（操作の一覧）

キーとマウスの割り当ては、設定（歯車のボタン）で変えられます。

■ 設定の保存場所
設定・本棚・履歴などは、karikari.exe と同じフォルダに保存します。
書き込めない場所に置いた時は、%APPDATA%\karikari に保存します
（その時、表紙のサムネイルは %LOCALAPPDATA%\karikari\thumbs）。
レジストリは使いません。

■ アンインストール
karikari フォルダごと削除してください。
%APPDATA%\karikari や %LOCALAPPDATA%\karikari があれば、それも削除してください。

■ 更新の確認
起動時に GitHub へ最新版の情報を確認します（1日1回程度）。
取得するのは最新版の情報だけです。設定で止められます。

■ ライセンス
karikari は GNU General Public License v3.0 で配布しています（同梱の LICENSE.txt）。
ソースコード: https://github.com/megamega39/karikari
同梱のライブラリ: 7z.dll（7-Zip、GNU LGPL）、libmpv-2.dll（mpv、GNU GPL）、
  karikari_ai.dll（waifu2x・ncnn など、MIT と BSD。同梱の LICENSE-AI.txt）
karikari.exe に組み込み: libwebp（BSD）、lunasvg・plutovg（MIT）

■ 不具合の報告・要望
https://github.com/megamega39/karikari/issues
メール: maguromap@gmail.com

------------------------------------------------------------

karikari - image, comic and video viewer for Windows

Requirements: Windows 10 / 11 (64-bit)
Usage: Extract the whole zip, then run karikari\karikari.exe. Press F1 for help.
Settings are saved next to karikari.exe (or in %APPDATA%\karikari if that
folder is not writable). No registry entries. To uninstall, delete the folder.
License: GNU GPL v3.0 (see LICENSE.txt). Source: https://github.com/megamega39/karikari
Contact: https://github.com/megamega39/karikari/issues / maguromap@gmail.com
