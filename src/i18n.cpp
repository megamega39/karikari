#include "i18n.h"
#include <unordered_map>

static std::wstring g_lang = L"ja";
static std::unordered_map<std::wstring, std::wstring> g_strings;

static void LoadJa()
{
    g_strings = {
        // ツリービュー
        {L"tree.desktop",    L"デスクトップ"},
        {L"tree.downloads",  L"ダウンロード"},
        {L"tree.documents",  L"ドキュメント"},
        {L"tree.pictures",   L"ピクチャ"},
        {L"tree.videos",     L"ビデオ"},
        {L"tree.music",      L"ミュージック"},
        {L"tree.localdisk",  L"ローカルディスク"},
        {L"tree.network", L"ネットワーク"},
        {L"net.searching", L"探しています…"},
        {L"net.none", L"見つかりませんでした"},
        {L"net.add", L"NAS・共有フォルダを追加…"},
        {L"net.rescan", L"探し直す"},
        {L"net.remove", L"一覧から外す"},
        {L"net.addtitle", L"NAS・共有フォルダを追加"},
        {L"net.prompt", L"NAS の名前か IP アドレス（例: 192.168.1.10）"},
        {L"net.badname", L"この名前は使えません"},
        {L"net.offline", L"つながりません"},
        {L"net.denied", L"アクセスできません"},
        // ファイルリスト
        {L"list.name",       L"名前"},
        {L"list.size",       L"サイズ"},
        {L"list.type",       L"種類"},
        {L"list.date",       L"更新日時"},
        {L"list.filter",     L"Filter"},
        // タイプ名
        {L"type.folder",     L"フォルダ"},
        {L"type.file",       L"ファイル"},
        {L"type.jpeg",       L"JPEG 画像"},
        {L"type.png",        L"PNG 画像"},
        {L"type.svg",        L"SVG 画像"},
        {L"type.psd",        L"PSD 画像"},
        {L"type.gif",        L"GIF 画像"},
        {L"type.bmp",        L"BMP 画像"},
        {L"type.webp",       L"WebP 画像"},
        {L"type.avif",       L"AVIF 画像"},
        {L"type.tiff",       L"TIFF 画像"},
        {L"type.ico",        L"アイコン"},
        {L"type.zip",        L"ZIP 書庫"},
        {L"type.7z",         L"7z 書庫"},
        {L"type.rar",        L"RAR 書庫"},
        {L"type.lzh",        L"LZH 書庫"},
        {L"type.pdf",        L"PDF 文書"},
        {L"type.epub",       L"EPUB 電子書籍"},
        // コンテキストメニュー
        {L"ctx.fullscreen",      L"全画面"},
        {L"ctx.copyimage",       L"画像をコピー"},
        {L"ctx.copypath",        L"パスをコピー"},
        {L"ctx.copyparentpath",  L"親フォルダパスをコピー"},
        {L"ctx.openassoc",       L"関連付けで開く"},
        {L"ctx.explorer",        L"エクスプローラーで表示"},
        {L"ctx.addfav",          L"お気に入りに追加"},
        {L"ctx.removefav",       L"お気に入りから削除"},
        {L"ctx.removehistory",   L"履歴から削除"},
        {L"ui.stars",          L"星マーク"},
        {L"settings.toolbarbuttons", L"画面の上に並ぶボタンを変える"},
        {L"toolbar.edit", L"変更する..."},
        {L"corr.title", L"画像の補正"},
        {L"corr.on", L"補正する"},
        {L"corr.own", L"この本だけの設定にする"},
        {L"corr.preset", L"プリセット"},
        {L"corr.preset.custom", L"（手動で調整）"},
        {L"corr.preset.none", L"補正なし"},
        {L"corr.preset.line", L"薄い線をくっきり"},
        {L"corr.preset.yellow", L"黄ばんだ本"},
        {L"corr.preset.dark", L"暗いスキャン"},
        {L"corr.preset.night", L"夜用"},
        {L"corr.save", L"保存..."},
        {L"corr.savename", L"プリセットの名前"},
        {L"corr.delete", L"削除"},
        {L"corr.tab.basic", L"基本"},
        {L"corr.tab.color", L"色"},
        {L"corr.tab.tone", L"明暗"},
        {L"corr.tab.edge", L"輪郭"},
        {L"corr.auto", L"自動補正"},
        {L"corr.brightness", L"明るさ"},
        {L"corr.contrast", L"コントラスト"},
        {L"corr.sharpen", L"シャープ"},
        {L"corr.gray", L"白黒にする"},
        {L"corr.tone", L"色"},
        {L"corr.tone.color", L"そのまま"},
        {L"corr.tone.gray", L"白黒"},
        {L"corr.tone.sepia", L"セピア"},
        {L"corr.paper", L"黄ばみ取り"},
        {L"corr.temperature", L"色温度"},
        {L"corr.saturation", L"鮮やかさ"},
        {L"corr.invert", L"明暗を反転する"},
        {L"corr.gamma", L"ガンマ"},
        {L"corr.inblack", L"黒にする明るさ"},
        {L"corr.inwhite", L"白にする明るさ"},
        {L"corr.outblack", L"いちばん暗い所"},
        {L"corr.outwhite", L"いちばん明るい所"},
        {L"corr.curve", L"トーンカーブ"},
        {L"corr.ch.all", L"全体"},
        {L"corr.ch.red", L"赤"},
        {L"corr.ch.green", L"緑"},
        {L"corr.ch.blue", L"青"},
        {L"corr.curvereset", L"まっすぐに戻す"},
        {L"corr.curvenote", L"線をクリックすると点が増え、ドラッグで動かせます。点の右クリックで消せます。灰色の山は、今のページの明るさの分布です"},
        {L"corr.radius", L"強調する幅"},
        {L"corr.threshold", L"ざらつきを避ける"},
        {L"corr.blur", L"ぼかし"},
        {L"corr.compare", L"押している間、元の絵"},
        {L"corr.reset", L"元に戻す"},
        {L"corr.close", L"閉じる"},
        {L"settings.correction.open", L"開く..."},
        {L"kb.correction", L"画像の補正の窓"},
        {L"kb.correction_toggle", L"画像の補正のオン・オフ"},
        {L"settings.toolbarbuttons.note", L"使わないボタンを隠したり、順番を入れ替えたりできます。押すとこの設定画面は閉じ（変えた設定は保存されます）、やり方が画面に出ます"},
        {L"settings.correction.note", L"薄い線や黄ばんだページ、暗いスキャンを見やすくします。元のファイルは変わりません"},
        {L"toolbar.help.title", L"ツールバーのボタンを編集中"},
        {L"toolbar.help", L"・動かす: ボタンを左ドラッグ（左右どちらの端へも動かせます）\n・隠す / 出す: ツールバーを右クリックして、チェックを切り替え\n・元に戻す: 右クリックのメニューの「初期の並びに戻す」\n\n終わったら、下のボタンか Esc キーを押してください"},
        {L"toolbar.done", L"編集を終える"},
        {L"toolbar.zoomnumber", L"拡大率の数字"},
        {L"toolbar.pagenumber", L"ページ数の表示"},
        {L"toolbar.reset", L"初期の並びに戻す"},
        {L"toolbar.arrangetip", L"ドラッグで並べ替え、右クリックで出す・隠す（Esc で終了）"},
        {L"viewer.detach",     L"ビューアーを別のウィンドウに切り離す"},
        {L"viewer.attach",     L"ビューアーをメインのウィンドウに戻す"},
        {L"ctx.removestar",    L"★を外す"},
        {L"stars.unrated", L"未評価"},
        {L"ctx.rate", L"星を付ける"},
        {L"ctx.rateclear", L"星を外す"},
        {L"status.ratingRemoved", L"星を外しました"},
        {L"stars.empty",       L"まだありません（ビューアーの上の星で付けられます）"},
        {L"history.empty",     L"まだ履歴はありません"},
        {L"dlg.starsclear",    L"★を全て外しますか？"},
        {L"ctx.removemissingstars", L"見つからない★を外す（%d件）"},
        {L"dlg.removemissingstars", L"見つからない★ %d件を外しますか？"},
        {L"shelf.empty",         L"この本棚には、まだ本がありません"},
        {L"shelf.books",         L"%d冊"},
        {L"folder.empty",        L"このフォルダには何もありません"},
        {L"shelf.none",          L"まだ本棚がありません"},
        {L"ctx.rename",          L"名前の変更"},
        {L"ctx.delete",          L"削除"},
        {L"ctx.properties",      L"プロパティ"},
        {L"open.media", L"画像・書庫・動画・音声"},
        {L"open.all", L"すべてのファイル"},
        // ダイアログ
        {L"dlg.confirm",    L"確認"},
        {L"dlg.delete",     L"「%s」を削除しますか？"},
        {L"dlg.settings",   L"設定"},
        // ステータスバー
        {L"status.cantplay",     L"再生できません（libmpv-2.dll を配置してください）"},
        {L"status.cantopen",     L"書庫を開けません（7z.dll が見つからないか非対応形式）"},
        {L"notice.extract",      L"zip をすべて展開してから起動してください。\n\nzip の中から直接起動すると必要なファイルが読み込めず、書庫や動画を開けません。設定も残りません。"},
        {L"notice.missing",      L"必要なファイルを読み込めないため、書庫を開けません。\nkarikari.exe と同じフォルダに置いてください。"},
        {L"status.loading",      L"読み込み中..."},
        {L"status.loadfailed", L"画像を読み込めません（壊れているか非対応の形式）"},
        {L"status.encrypted", L"パスワード付きの書庫には対応していません"},
        {L"status.nofiles", L"表示できるファイルがありません"},
        {L"status.notfound", L"ファイルが見つかりません"},
        {L"viewer.zone.prevpage", L"前のページ"},
        {L"viewer.zone.nextpage", L"次のページ"},
        {L"viewer.zone.prevbook", L"前の書庫"},
        {L"viewer.zone.nextbook", L"次の書庫"},
        {L"viewer.zone.prevfolder", L"前のフォルダ"},
        {L"viewer.zone.nextfolder", L"次のフォルダ"},
        {L"status.nospace", L"ディスクの空きが足りないため、中の書庫を開けません"},
        // ナビバー
        {L"nav.history",    L"履歴"},
        {L"nav.favorites",  L"お気に入り"},
        // UI・ナビバー
        {L"ui.folder",      L"フォルダ"},
        {L"ui.treetop",     L"一番上へ"},
        {L"ui.treebottom",  L"一番下へ"},
        {L"ui.treereveal",  L"開いている場所を表示"},
        {L"ui.address",     L" アドレス(A)"},
        {L"ui.bookshelf",   L"本棚"},
        {L"ui.history",     L"履歴"},
        {L"ui.settings",    L"設定"},
        {L"ui.help",        L"ヘルプ"},
        {L"nav.back",       L"戻る"},
        {L"nav.forward",    L"進む"},
        {L"nav.up",         L"上へ"},
        {L"nav.simple_viewertb", L"ビューアーのツールバーを表示（シンプルモード）"},
        {L"nav.refresh",    L"更新"},
        {L"nav.list",       L"リスト表示"},
        {L"nav.grid",       L"グリッド表示"},
        {L"nav.hover",      L"ホバープレビュー"},
        {L"nav.toggle_bars", L"バーを隠す"},
        {L"nav.toggle_sidebar", L"サイドバー非表示"},
        {L"nav.toggle_viewertb", L"右の画面のツールバーを隠す"},
        {L"nav.toggle_navbar", L"ナビゲーションバー非表示"},
        {L"nav.toggle_addressbar", L"アドレスバー表示切替"},
        {L"menu.open",        L"開く..."},
        {L"menu.open_folder", L"フォルダを開く..."},
        {L"menu.simple_mode", L"シンプルモード"},
        {L"kb.fit_window",  L"ウィンドウに合わせる"},
        {L"kb.fit_width",   L"幅に合わせる"},
        {L"kb.fit_height",  L"高さに合わせる"},
        {L"kb.original",    L"等倍"},
        {L"kb.zoom_in",     L"拡大"},
        {L"kb.zoom_out",    L"縮小"},
        {L"kb.view_auto",   L"自動判定"},
        {L"kb.view_single", L"単独表示"},
        {L"kb.view_spread", L"見開き"},
        {L"kb.binding",     L"綴じ方向"},
        {L"kb.rotate",      L"時計回りに回転"},
        {L"kb.prev_page",      L"前のページ"},
        {L"kb.next_page",      L"次のページ"},
        {L"kb.first_page",     L"最初のページ"},
        {L"kb.last_page",      L"最後のページ"},
        {L"kb.prev_archive",   L"前の書庫"},
        {L"kb.next_archive",   L"次の書庫"},
        {L"kb.nav_back",       L"戻る"},
        {L"kb.nav_forward",    L"進む"},
        {L"kb.nav_up",         L"親フォルダへ"},
        {L"kb.open_item",      L"開く/展開・折畳み"},
        {L"kb.fullscreen",     L"全画面切替"},
        {L"kb.zoom_reset",     L"ズームリセット"},
        {L"kb.copy_image",     L"画像コピー"},
        {L"kb.rotate_ccw",     L"反時計回りに回転"},
        {L"kb.rename",         L"名前変更"},
        {L"kb.delete_file",    L"ファイル削除"},
        {L"kb.play_pause",     L"再生/一時停止"},
        {L"kb.refresh",        L"更新"},
        {L"kb.help",           L"ヘルプ"},
        {L"kb.escape",         L"全画面解除"},
        {L"kb.bookshelf",      L"本棚切替"},
        {L"kb.history",        L"履歴切替"},
        {L"kb.stars",         L"★画面切替"},
        {L"kb.keep_zoom",     L"拡大率を保つ"},
        {L"kb.simple_viewer_toolbar", L"ビューアーのツールバーを表示（シンプルモード）"},
        {L"kb.list_view",      L"リスト表示"},
        {L"kb.grid_view",      L"グリッド表示"},
        {L"kb.hover_preview",  L"ホバープレビュー"},
        {L"kb.settings",       L"設定"},
        {L"kb.view_cycle",     L"表示モード切替"},
        {L"kb.image_only",    L"画像だけ表示（シンプルモード＋サイドバーを隠す）"},
        {L"kb.page_list",     L"サムネイル一覧"},
        {L"kb.search",     L"深い絞り込み"},
        {L"ui.search",     L"深い絞り込み（下の階層まで探す）"},
        {L"search.cue",     L"「%s」の下を深く探す…"},
        {L"search.running",     L"検索中…"},
        {L"search.count",     L"%d 件"},
        {L"search.limit",     L"%d 件（上限）"},
        {L"ctx.searchhere",     L"このフォルダ以下を検索…"},
        {L"kb.slideshow",     L"自動ページ送り"},
        {L"kb.detach_viewer",  L"ビューアーを切り離す・戻す"},
        {L"kb.rate_1", L"星 1 を付ける・外す"},
        {L"kb.rate_2", L"星 2 を付ける・外す"},
        {L"kb.rate_3", L"星 3 を付ける・外す"},
        {L"kb.rate_4", L"星 4 を付ける・外す"},
        {L"kb.rate_5", L"星 5 を付ける・外す"},
        {L"kb.slideshow_shuffle",     L"自動ページ送りのシャッフル"},
        {L"slideshow.shuffle",     L"シャッフル（ランダムに表示）"},
        {L"slideshow.interval",     L"自動ページ送りの間隔"},
        {L"slideshow.seconds",     L"%d 秒"},
        {L"slideshow.second1",     L"%d 秒"},
        {L"slideshow.tip",     L"右クリックで間隔を選べます"},
        {L"kb.bind_ltr",       L"左綴じ"},
        {L"kb.bind_rtl",       L"右綴じ"},
        // コンテキストメニュー（本棚）
        {L"ctx.addshelf",       L"本棚に追加"},
        {L"ctx.removeshelf",    L"本棚から解除"},
        {L"ctx.newshelf",       L"新しい本棚を作成..."},
        {L"ctx.shelfascat",     L"フォルダを本棚として追加"},
        {L"ctx.shelfname",      L"新しい本棚を作成"},
        {L"ctx.shelfprompt",    L"本棚名を入力してください:"},
        {L"ctx.deleteshelf",    L"この本棚を削除"},
        // ソートメニュー
        {L"sort.asc",           L"昇順"},
        {L"sort.desc",          L"降順"},
        // ツールバー・パネル
        {L"ui.clearall",        L"全削除"},
        {L"ui.renamethis",      L"名前を変更"},
        {L"ui.filter",          L"フィルター..."},
        {L"edit.undo", L"元に戻す"},
        {L"edit.cut", L"切り取り"},
        {L"edit.copy", L"コピー"},
        {L"edit.paste", L"貼り付け"},
        {L"edit.delete", L"削除"},
        {L"edit.selectall", L"すべて選択"},
        // ドライブ種別
        {L"drive.network",      L"ネットワークドライブ"},
        {L"drive.removable",    L"リムーバブルディスク"},
        {L"drive.cdrom",        L"CD/DVDドライブ"},
        {L"drive.local",        L"ローカルディスク"},
        // メディアツールチップ
        {L"media.repeat.off",   L"くり返し: なし"},
        {L"media.repeat.one",   L"くり返し: 1本を繰り返す"},
        {L"media.repeat.next",  L"くり返し: 次の動画・音声を続けて再生"},
        {L"media.autoplay",     L"自動再生"},
        {L"media.speed",        L"再生速度"},
        {L"media.volume",       L"音量"},
        // 確認ダイアログ
        {L"dlg.bookshelfclear", L"本棚の登録をすべて削除しますか？"},
        {L"dlg.shelfdelete", L"この本棚を削除しますか？（ファイルは削除されません）"},
        {L"dlg.historyclear",   L"履歴を全て削除しますか？"},
        // グループ名（履歴）
        {L"group.today",        L"今日"},
        {L"group.yesterday",    L"昨日"},
        {L"group.thisweek",     L"今週"},
        {L"group.lastweek",     L"先週"},
        {L"group.older",        L"それ以前"},
        // 設定ダイアログ
        {L"settings.tab.general",   L"一般"},
        {L"settings.tab.shortcuts", L"ショートカット"},
        {L"settings.nav",           L"ナビゲーション"},
        {L"settings.wrap",          L"端でループする（最後から最初に戻る）"},
        {L"settings.spreadfirst",   L"見開き時に最初のページを単独表示する"},
        {L"settings.spreadfirst.note", L"見開きの時、1 ページ目（表紙）だけは 1 枚で出します"},
        {L"settings.reversepage",   L"ページ送りボタンと画面クリック操作の左右で、右を次のページにする"},
        {L"settings.clickzones",    L"画像のクリックで操作する"},
        {L"settings.zonemore", L"場所を増やす（周りを 20 か所にする）"},
        {L"settings.gesture",      L"マウスジェスチャーを使う"},
        {L"settings.gesturetrail", L"ジェスチャーの軌跡を表示"},
        {L"settings.gesturecolor", L"軌跡の色"},
        {L"settings.gesturecolor.orange", L"オレンジ"},
        {L"settings.gesturecolor.green", L"グリーン"},
        {L"settings.gesturecolor.cyan", L"シアン"},
        {L"settings.gesturecolor.red", L"赤"},
        {L"settings.gesturecolor.yellow", L"黄"},
        {L"settings.gesturecolor.system", L"Windows の強調色"},
        {L"settings.viewermenu", L"右の画面（ビューアーと一覧）で右クリックメニューを出す"},
        {L"settings.gesturebutton", L"ジェスチャーのボタン"},
        {L"settings.gesturebutton.right", L"右ボタン"},
        {L"settings.gesturebutton.left", L"左ボタン（ビューアーのみ）"},
        {L"settings.gesturebutton.both", L"右と左（左はビューアーのみ）"},
        {L"settings.tab.gesture", L"マウスジェスチャー"},
        {L"settings.tab.click", L"画面クリック操作"},
        {L"settings.zone.none", L"なし"},
        {L"settings.zone.help", L"画像をいくつかの場所に分け、真ん中以外の場所ごとに左クリックの操作を選べます。真ん中はダブルクリックで全画面、ドラッグで移動です。"},
        {L"settings.zone.edge", L"操作する場所の広さ（%）。小さくすると、左右と上下の操作する場所が狭くなり、何もしない真ん中が広がります"},
        {L"settings.zone.prevbook", L"前の書庫・フォルダ"},
        {L"settings.zone.nextbook", L"次の書庫・フォルダ"},
        {L"settings.gesture.add", L"追加"},
        {L"settings.gesture.edit", L"変更"},
        {L"settings.gesture.remove", L"削除"},
        {L"settings.gesture.reset", L"ジェスチャーを初期値に戻す"},
        {L"settings.gesture.draw", L"ここでマウスのボタンを押したまま動かして描いてください"},
        {L"settings.gesture.clear", L"クリア"},
        {L"settings.gesture.title", L"ジェスチャーの設定"},
        {L"settings.gesture.limit", L"4画まで。同じ向きは続けて描けません"},
        {L"settings.fileload",      L"ファイル読み込み"},
        {L"settings.recursive",     L"サブフォルダも含めて画像を表示（再帰表示）"},
        {L"settings.recursive.note", L"フォルダを開いた時、中のサブフォルダの画像もまとめて一覧に並べます"},
        {L"settings.media",         L"メディア"},
        {L"settings.autoplay",      L"動画・音声を自動再生"},
        {L"settings.perf",          L"パフォーマンス"},
        {L"settings.memsection",    L"メモリ"},
        {L"settings.cache",         L"キャッシュメモリ上限 (MB)"},
        {L"settings.cache.note", L"先読みした画像を覚えておくメモリの上限です。大きいほど、ページを戻った時に速く出ます"},
        {L"settings.thumbdisksection", L"サムネイルの保存"},
        {L"settings.thumbdisk",     L"書庫・フォルダの表紙をディスクに保存する（次から速く表示できます）"},
        {L"settings.thumbdiskmb",   L"上限 (MB)"},
        {L"settings.thumbdiskused", L"使用量: %s"},
        {L"settings.thumbdiskclear",L"保存したサムネイルを削除"},
        {L"settings.thumbdisknote",  L"上限を超えると、長く使っていないものから自動で削除します。"},
        {L"settings.thumbdiskclearconfirm", L"保存したサムネイル（%s）をすべて削除しますか？\n\n元の画像や書庫は消えません。\nサムネイルは次に表示した時に作り直されます（その時は少し時間がかかります）。"},
        {L"settings.display",       L"表示"},
        {L"settings.uisection", L"UI 表示"},
        {L"settings.enlarge",       L"「ウィンドウに合わせる」で小さい画像も拡大する"},
        {L"settings.archivelist",   L"書庫を開いたらサムネイル一覧を表示"},
        {L"settings.keepzoom",      L"ページを替えても拡大率を保つ（次のページは読み始めの端から表示）"},
        {L"settings.keeprotation",  L"同じ本・フォルダの中では、画像の回転を保つ"},
        {L"settings.theme", L"テーマ"},
        {L"settings.theme.light", L"ライト"},
        {L"settings.theme.dark", L"ダーク"},
        {L"settings.checkupdate", L"起動時に更新を確認する"},
        {L"settings.language", L"言語"},
        {L"settings.updates", L"更新"},
        {L"notice.openfail", L"ブラウザを開けませんでした。次のページを開いてください。"},
        {L"notice.copyurl", L"URL をコピー"},
        {L"settings.threshold",     L"縦長とみなす比率（幅÷高さ）"},
        {L"settings.threshold.note", L"表示が「自動」の時、幅÷高さがこの値以下のページを縦長とみなし、2 枚並べます"},
        {L"settings.thumbsize",     L"グリッドサムネイルサイズ (px)"},
        {L"settings.thumbsize.note", L"グリッド表示（サムネイルの一覧）の画像の大きさです"},
        {L"settings.previewsize",   L"ホバープレビューサイズ (px)"},
        {L"settings.previewsize.note", L"ナビバーのプレビューがオンの時、ツリーや一覧の画像・書庫にカーソルを乗せると出るプレビューの大きさです"},
        {L"settings.fontsize",      L"フォントサイズ"},
        {L"settings.fontsize.note", L"ツリー・ファイル一覧・履歴・ステータスバーなど、左側と下の文字の大きさです"},
        {L"settings.navbarscale",      L"ナビバーのボタンの大きさ (%)"},
        {L"settings.navbarscale.note", L"一番上の列（戻る・進む・本棚・設定など）のボタンの大きさです。50〜100 で、100 が元の大きさです"},
        {L"settings.showaddress",   L"アドレスバーを表示"},
        {L"settings.showstatus",    L"ステータスバーを表示"},
        {L"settings.autohidetoolbar", L"ビューアーのツールバーは、カーソルを合わせた時だけ出す"},
        {L"settings.detachedtoolbar", L"切り離した窓でもツールバーを常に表示する"},
        {L"settings.hidefilelist", L"ファイル一覧だけを隠す（ツリーを広げる）"},
        {L"settings.simplehidesidenav", L"シンプルモードでサイドバーを隠した時は、上の小さなボタンの列も隠す"},
        {L"settings.simplehidesidenav.note", L"窓の一番上にカーソルを寄せると、列を画像の上に出します"},
        {L"settings.pagegauge",       L"ビューアーの下にカーソルを寄せるとページゲージを出す"},
        {L"settings.pagegaugealways", L"ページゲージを常に表示する（画像と重ねない）"},
        {L"settings.hidecursor",      L"画像の上でマウスを動かさないでいると、カーソルを隠す"},
        {L"settings.aisection", L"AI"},
        {L"settings.aiupscale", L"拡大表示される画像を AI で高画質にする"},
        {L"settings.aiupscale.note", L"漫画やイラスト向けの画像拡大 AI「waifu2x」が、縦横 2 倍に描き直して線や文字をくっきりさせ、JPEG のざらつきを取ります。この PC の GPU で処理し、画像を外へ送りません。元のファイルは変わりません。効くのは、元の大きさより大きく表示している画像だけです"},
        {L"status.ainotavailable", L"AI の高画質は、この PC では使えません"},
        {L"settings.starrating", L"5 段階の星評価を使う"},
        {L"settings.starrating.note", L"オンにすると、ツールバーの星をクリックして本や画像に ★1〜5 を付けられます。付けた物は、★画面に星の数ごとに並びます"},
        {L"settings.action",        L"アクション"},
        {L"settings.key",           L"キー"},
        {L"settings.addkey",        L"割り当てを追加..."},
        {L"settings.removekey",     L"割り当てを削除"},
        {L"settings.resetkeys",     L"キーを初期値に戻す"},
        {L"settings.resetall",      L"すべて初期値に戻す"},
        {L"settings.ok",            L"OK"},
        {L"settings.cancel",        L"キャンセル"},
        {L"settings.resetconfirm",  L"すべての設定を初期値に戻しますか？"},
        {L"settings.keycapture",    L"キー入力"},
        {L"settings.keyprompt",     L"キー・マウスボタン・ホイールを操作してください。\n\nダブルクリックと、Ctrl / Shift / Alt を押しながらの\n左/右クリックは、このウィンドウの上で行ってください。"},
        {L"input.left", L"左クリック"},
        {L"input.right", L"右クリック"},
        {L"input.middle", L"中ボタン"},
        {L"input.x1", L"サイドボタン(戻る)"},
        {L"input.x2", L"サイドボタン(進む)"},
        {L"input.wheel_up", L"ホイール上"},
        {L"input.wheel_down", L"ホイール下"},
        {L"input.tilt_left", L"チルト左"},
        {L"input.tilt_right", L"チルト右"},
        {L"input.mid_wheel_up", L"中ボタン+ホイール上"},
        {L"input.mid_wheel_down", L"中ボタン+ホイール下"},
        {L"input.dblclick", L"ダブルクリック"},
        {L"input.gesture", L"ジェスチャー"},
        {L"gesture.none", L"（なし）"},
        {L"settings.keyprompt.gesture", L"右ボタンを押したまま動かすと、マウスジェスチャーとして登録します。"},
        {L"kb.zoom_in_smooth", L"なめらかに拡大"},
        {L"kb.zoom_out_smooth", L"なめらかに縮小"},
        {L"settings.keyconflict", L"この入力は上の操作に割り当て済みです。付け替えますか？"},
        // ヘルプダイアログ
        {L"help.title",         L"ヘルプ - karikari の使い方"},
        {L"help.tab.basic",     L"基本操作"},
        {L"help.tab.view",      L"表示モード"},
        {L"help.tab.tree",      L"ツリービュー"},
        {L"help.tab.file",      L"ファイル操作"},
        {L"help.tab.settings",  L"設定"},
        {L"help.tab.about",     L"このアプリについて"},
        {L"help.version",       L"バージョン 1.0.0"},
        {L"help.subtitle",      L"画像・動画・書庫ビューア"},
        {L"help.authorlabel",   L"作者:"},
        {L"help.authorname",    L"shimao"},
        {L"help.desclabel",     L"説明:"},
        {L"help.desc1",         L"ZIP/RAR/7z 書庫をそのまま閲覧。見開き表示や動画再生にも対応。"},
        {L"help.desc2",         L""},
        {L"help.close",         L"閉じる"},
        {L"help.checkupdate",    L"更新を確認"},
        {L"help.update.checking", L"確認中..."},
        {L"help.update.latest",  L"最新バージョンです"},
        {L"help.update.available", L"v%s が利用可能です"},
        {L"update.popup", L"新しい版 %s があります。\nダウンロードページを開きますか？"},
        {L"help.update.error",   L"確認できませんでした"},
        {L"help.update.download", L"ダウンロード"},
        {L"help.text.basic",
            L"■ 画像を見る\r\n"
            L"  ・左側のツリーやファイルリストからフォルダや書庫を選んで開けます\r\n"
            L"  ・← → キーやマウスホイールでページをめくれます\r\n"
            L"  ・Home / End で最初や最後のページに飛べます\r\n"
            L"  ・「{settings.clickzones}」は初めからオンです（ビューアーのツールバーのカーソルのボタンで切り替え）。画像を 13 か所に分け、場所ごとに操作が決まっています\r\n"
            L"  ・「{settings.tab.click}」タブの「{settings.zonemore}」をオンにすると、上下の段は 7 つ、左右の列は上・真ん中・下の 3 つずつになり、周りが 20 か所になります（足した場所は初めは「{settings.zone.none}」）。足した場所を「{settings.zone.none}」にしておくと、その分は隣の真ん中のボタンに含まれます\r\n"
            L"  ・「{settings.tab.click}」タブの「操作する場所の広さ」で、左右と上下の操作する場所をまとめて狭くできます（5〜25%。19 が初期の広さ。横の図で広さが分かります）\r\n"
            L"  ・既定では、左右でページ（左が次）、上の左端・右端で最後・最初のページ、上下の真ん中で前後の書庫・フォルダ、上の内側で「{kb.image_only}」と親フォルダへ、下の段で本棚・履歴・サムネイル一覧・★\r\n"
            L"  ・「{settings.reversepage}」をオンにすると、ページと最初・最後のページの左右が逆になります\r\n"
            L"  ・場所ごとの操作は、設定の「{settings.tab.click}」タブで真ん中以外の場所それぞれ変えられます（真ん中はダブルクリックで全画面）\r\n"
            L"  ・ヘルプのキーは初期値です。設定の「{settings.tab.shortcuts}」で変えられます\r\n"
            L"\r\n"
            L"■ 書庫ファイルを開く\r\n"
            L"  ・ZIP、7z、RAR、TAR（tar.gz なども）、CBZ、CBR、CB7、CBT、LZH の書庫に対応しています\r\n"
            L"  ・PDF と画像の EPUB も書庫と同じように、1冊の本として開けます\r\n"
            L"  ・書庫を開いている時は、↑ ↓ キーで同じフォルダにある前後の書庫に移動できます\r\n"
            L"  ・全画面でフォルダを見ている時は、↑ ↓ キーで前後のフォルダに移動できます\r\n"
            L"\r\n"
            L"■ 動画・音声を再生する\r\n"
            L"  ・Space キーで再生と一時停止を切り替えられます\r\n"
            L"  ・再生バーの「A」ボタンで自動再生のオン/オフを切り替えられます\r\n"
            L"  ・再生バーのくり返しボタンは、押すたびに「なし」「1本を繰り返す」「同じフォルダ・書庫の次の動画・音声を続けて再生」と替わります。「{settings.wrap}」がオンなら、最後の次は最初に戻ります\r\n"
            L"\r\n"
            L"■ 書庫のサムネイル一覧\r\n"
            L"  ・書庫を開くと、まず中の画像が右にサムネイルで並びます。クリックでそのページを表示します\r\n"
            L"  ・ページを見ている時に「{kb.nav_up}」（Alt+↑）を押すと、一覧に戻ります\r\n"
            L"  ・ホイールを押し込みながら上下、または Ctrl+ホイールで、サムネイルの大きさを変えられます\r\n"
            L"  ・ビューアーツールバーのボタンで「{settings.archivelist}」を切り替えられます\r\n"
            L"\r\n"
            L"■ マウスジェスチャー\r\n"
            L"  ・ビューアーと右のサムネイル一覧の上で、右ボタンを押したまま動かして離すと操作できます\r\n"
            L"  ・← {kb.nav_back}　→ {kb.nav_forward}　↑ {kb.prev_archive}　↓ {kb.next_archive}　↑↓ {kb.nav_up}　↓← {kb.last_page}　↓→ {kb.first_page}\r\n"
            L"  ・途中で Esc か左クリックを押すと取り消せます\r\n"
            L"  ・設定の「{settings.tab.gesture}」タブで割り当てを変えたり、左ボタンでも描けるようにしたりできます\r\n"},
        {L"help.text.view",
            L"■ 見開き表示\r\n"
            L"  ・自動モードでは、縦長の画像は見開き、横長の画像は単独で表示します\r\n"
            L"  ・1キーで単独、2キーで見開き、3キーで自動に切り替えられます\r\n"
            L"  ・{kb.binding}（B）: {kb.bind_ltr}と{kb.bind_rtl}を切り替えます\r\n"
            L"\r\n"
            L"■ ズーム（拡大・縮小）\r\n"
            L"  ・Ctrl を押しながらマウスホイールでなめらかに拡大・縮小できます\r\n"
            L"  ・ホイールを押し込みながら回しても、なめらかに拡大・縮小できます\r\n"
            L"  ・Ctrl+0 で拡大率を100%に戻せます。元の大きさで見るには「{kb.original}」を使います\r\n"
            L"  ・拡大率の右の鍵のボタンで「{settings.keepzoom}」を切り替えます（拡大率の右クリックでも同じ）\r\n"
            L"\r\n"
            L"■ 回転\r\n"
            L"  ・ツールバーの回転ボタン、または Ctrl+R で画像を回転できます\r\n"
            L"  ・回転は、同じ本・フォルダの中ではページを替えても保たれます（設定の「{settings.keeprotation}」でオフにできます）。2ページ表示の間は回転できません\r\n"
            L"\r\n"
            L"■ 全画面表示\r\n"
            L"  ・F11 キーで全画面に切り替えられます\r\n"
            L"  ・Esc キーで元に戻ります\r\n"
            L"  ・{menu.simple_mode}（X）: バーを隠し、サイドバーだけを残します\r\n"
            L"  ・ナビバー右側の、下に区切りのある窓の形のボタンで、ツリーの下のファイル一覧だけを隠し、ツリーを下まで広げられます。もう一度押すと戻ります。隠していてもページは今まで通り送れます\r\n"
            L"  ・その隣の、上に区切りのある窓の形のボタンで、右の画面のツールバーだけを隠せます。もう一度押すと戻ります\r\n"
            L"  ・ダブルクリックでも全画面を切り替えられます（操作を割り当てた場所では全画面にならず、その操作になります。既定では真ん中で全画面になります）\r\n"
            L"\r\n"
            L"■ バーの表示\r\n"
            L"  ・設定の「{settings.display}」で、アドレスバーとステータスバーを隠せます\r\n"
            L"  ・アドレスバー（パスを打って飛べる欄）は初めは隠れています。出すには「{settings.showaddress}」をオンにします\r\n"
            L"  ・同じ所の「{settings.autohidetoolbar}」をオンにすると、ツールバーはカーソルを右の画面のいちばん上に合わせた時だけ出て、画像は右の画面いっぱいに表示されます\r\n"
            L"\r\n"
            L"■ ページゲージ\r\n"
            L"  ・ビューアーの下にカーソルを寄せると帯が出ます。押すかドラッグでそのページへ飛べ、ページの小さな絵と番号が出ます\r\n"
            L"  ・設定の「{settings.display}」の「{settings.pagegauge}」で切れます\r\n"
            L"  ・「{settings.pagegaugealways}」をオンにすると、ビューアーの下に細い帯がいつも出て、ページ番号も見えます。画像は帯の上の範囲に収まり、重なりません。動画と、画像が 1 枚だけの時は出ません\r\n"
            L"\r\n"
            L"■ カーソルを隠す\r\n"
            L"  ・画像の上でマウスを 3 秒動かさないでいると、カーソルと、カーソルの場所に出る操作の印が消えます。動かすと戻ります。消えている間も、クリックやホイールはそのまま使えます\r\n"
            L"  ・設定の「{settings.display}」の「{settings.hidecursor}」で切れます\r\n"
            L"\r\n"
            L"■ タッチ操作\r\n"
            L"  ・ピンチで拡大・縮小、横に払って前後のページへ、拡大中はドラッグで画像を動かせます\r\n"
            L"\r\n"
            L"■ 自動ページ送り\r\n"
            L"  ・ビューアーのツールバーの再生のボタンか A キーで始める・止める。ボタンの右クリックで間隔（1〜60 秒）を選べます\r\n"
            L"  ・メニューの「シャッフル」をオンにすると、今のフォルダ・書庫の中からランダムに選んで表示します（同じ画像が続くこともあり、止まらずに続きます）。手でめくる時は普通の順です\r\n"
            L"  ・自分でページをめくっても続き、待ち時間は最初からになります。本の最後では「{settings.wrap}」に従います（オフなら止まる）\r\n"
            L"  ・動画・音声のページと、サムネイルの並びを出している間は送らずに待ちます\r\n"
            L"\r\n"
            L"■ {corr.title}\r\n"
            L"  ・E キーか、設定の「{settings.display}」の「{corr.title}」の「{settings.correction.open}」で窓が開きます。開いたままページをめくれ、値を変えるとすぐ絵に出ます。元のファイルは変わりません\r\n"
            L"  ・「{corr.preset}」で近い物を選び、つまみで合わせます。つまみの右クリックで、その項目だけ初めの値に戻ります。「{corr.save}」で自分の設定を残せます\r\n"
            L"  ・Shift+E でオン・オフできます。「{corr.own}」を付けると、その本の値だけ別に覚えます\r\n"
            L"  ・ツールバーのボタンは初めは隠れています（ツールバーの編集で出せます）。動画とサムネイルには効きません\r\n"
            L"\r\n"
            L"■ {settings.aiupscale}\r\n"
            L"  ・使っている AI は「waifu2x」です。たくさんのイラストを学習した AI で、画像を縦横 2 倍に描き直し、ぼやけた線や文字をくっきりさせ、JPEG のざらつきを取ります。漫画やイラスト向けで、写真では細かい質感が消えることがあります\r\n"
            L"  ・効くのは、元の大きさより大きく表示している画像だけです。小さい画像は「{settings.enlarge}」をオンにするか、ズームで拡大してください。画面より大きい画像は縮めて表示しているので、変わりません\r\n"
            L"  ・まず普段の絵を出し、できたら差し替えます。この PC の GPU で処理するので、インターネットには送りません。Vulkan に対応した GPU が必要です。元のファイルは変わりません\r\n"
            L"  ・PDF、動画、動く画像、透明な所のある画像、約 420 万画素を超える画像には効きません。設定の「{settings.tab.shortcuts}」でキーを割り当てると、オンとオフを見比べられます\r\n"
            L"\r\n"
            L"■ ビューアーを切り離す・戻す\r\n"
            L"  ・ビューアーツールバーの右端のボタンで、ビューアーを別のウィンドウに切り離せます。切り離したウィンドウを閉じると元に戻ります。切り離したウィンドウでは、ツールバーは一番上にカーソルを寄せた時だけ出ます。設定の「{settings.display}」の「{settings.detachedtoolbar}」をオンにすると、常に出ます（動画と全画面の時を除く）\r\n"},
        {L"help.text.tree",
            L"■ 4つのモード\r\n"
            L"  ・通常モード: お気に入り、よく使うフォルダ、ドライブが表示されます\r\n"
            L"  ・本棚モード: 自分で登録した書庫やフォルダだけを表示します\r\n"
            L"    本棚を作って整理できます\r\n"
            L"  ・履歴モード: 過去に開いた書庫と動画・音声が新しい順に並びます\r\n"
            L"  ・★モード: 星を付けた物が、星の数ごとに並びます\r\n"
            L"  ・シンプルモードでは、ツリーの上の小さなボタンで切り替えや設定ができ、ビューアーのツールバーも出せます\r\n"
            L"  ・シンプルモードでサイドバーを隠した時は、上の小さなボタンの列も隠せます（設定）。窓の一番上にカーソルを寄せると出ます\r\n"
            L"  ・⤒ {ui.treetop}　○ {ui.treereveal}　⤓ {ui.treebottom}\r\n"
            L"\r\n"
            L"■ お気に入り\r\n"
            L"  ・フォルダや書庫を右クリック→「{ctx.addfav}」で登録できます\r\n"
            L"  ・解除するには、右クリック→「{ctx.removefav}」を選びます（ファイルは消えません）\r\n"
            L"\r\n"
            L"■ 本棚\r\n"
            L"  ・右クリック→「{ctx.addshelf}」で、選んだ本棚に登録できます\r\n"
            L"  ・フォルダを右クリック→「{ctx.shelfascat}」で、\r\n"
            L"    中のフォルダ・書庫・画像をまとめて登録できます\r\n"
            L"  ・こうして作った棚は、元のフォルダの中身が変わると、棚を出す時に合わせて増えたり減ったりします\r\n"
            L"\r\n"
            L"■ 星（5 段階）と★画面\r\n"
            L"  ・ビューアーツールバーの 5 つの星にカーソルを乗せてクリックすると、見ている画像・動画・本に ★1〜5 を付けられます\r\n"
            L"    （書庫・PDF は書庫まるごとに付きます。Ctrl+1〜5、右クリック→「{ctx.rate}」でも同じ）\r\n"
            L"  ・同じ数をもう一度押すと外れます\r\n"
            L"  ・★ボタン（ナビバー）で★画面を出すと、本棚と同じ形で、星の数ごとの棚が並びます。中の物をクリックすると元の場所で開きます\r\n"
            L"  ・設定の「{settings.display}」の「{settings.starrating}」で、星を付けるボタンを隠せます。付けた星は残ります\r\n"
            L"\r\n"
            L"■ NAS・ほかのパソコン（ネットワーク）\r\n"
            L"  ・ツリーのドライブの下の「{tree.network}」を開くと、同じネットワークの NAS やパソコンが並びます（全部出るまで 30 秒ほどかかることがあります）\r\n"
            L"  ・出てこない時は「{net.add}」を押して、NAS の名前か IP アドレスを入れます。外すには、右クリック→「{net.remove}」を選びます\r\n"
            L"  ・パスワードが要る時は Windows の画面が出ます。karikari の設定には保存しません\r\n"
            L"  ・「{net.offline}」と出た時は、いったん閉じて開き直すと、もう一度つなぎます\r\n"
            L"\r\n"
            L"■ ツリーを絞り込む\r\n"
            L"  ・見出しの行の入力欄に文字を打つと、名前にその文字を含むものだけが残ります\r\n"
            L"  ・通常モード: 開いているフォルダの中から探します（閉じているフォルダの中は探しません）\r\n"
            L"  ・本棚モード: 登録しているすべての本棚と本から探します\r\n"
            L"  ・合ったものは太字になります。欄を空にすると元に戻ります\r\n"
            L"  ・モードを切り替えると、欄は空に戻ります\r\n"},
        {L"help.text.file",
            L"■ ファイル一覧の表示方法\r\n"
            L"  ・上部のボタンでリスト表示とグリッド（サムネイル）表示を切り替えられます\r\n"
            L"  ・グリッド表示の上で Ctrl+ホイール、またはホイールを押し込みながら上下で、サムネイルの大きさを変えられます\r\n"
            L"  ・{nav.hover}（P）: 画像や書庫にマウスを乗せると、プレビューを表示します\r\n"
            L"\r\n"
            L"■ 名前を変更する\r\n"
            L"  ・ファイルやフォルダを選んで F2 キーを押すと、その場で名前を編集できます\r\n"
            L"\r\n"
            L"■ ファイルを削除する\r\n"
            L"  ・Delete キーまたは右クリックメニューから削除できます\r\n"
            L"  ・削除したファイルはごみ箱に入ります。ごみ箱を使えない場所（ネットワークなど）では\r\n"
            L"    完全に削除するかを確認します\r\n"
            L"\r\n"
            L"■ ファイルを絞り込む\r\n"
            L"  ・ファイルリストの上にある入力欄に文字を入れると、\r\n"
            L"    名前に一致するファイルだけが表示されます\r\n"
            L"\r\n"
            L"■ 下の階層まで探す（深い絞り込み）\r\n"
            L"  ・ツリーの絞り込み欄の右の虫めがねのボタン（Ctrl+Shift+F）を押すと、絞り込み欄が深く探すようになります。もう一度押すと元に戻ります\r\n"
            L"  ・欄に名前の一部を入れて Enter を押すと、ツリーで選んでいるフォルダから下を全部たどります（書庫の中は探しません）\r\n"
            L"  ・ツリーは、そのフォルダまでの道と、名前に一致したフォルダ・書庫・画像・動画だけの形になります。一致した物は太字です\r\n"
            L"  ・行を押すと通常のツリーと同じく開きます（画像なら、そのフォルダを開いてその画像を出します）\r\n"
            L"  ・フォルダを右クリックして「このフォルダ以下を検索…」でも、そのフォルダから探せます\r\n"
            L"  ・空白で区切ると、すべての言葉を含む物だけが出ます。Esc で止め、欄を空にすると元のツリーに戻ります\r\n"},
        {L"help.text.settings",
            L"  ・言語とテーマ（{settings.theme.light} / {settings.theme.dark}）は選ぶとすぐに切り替わり、\r\n"
            L"    「{settings.ok}」を押すと保存されます\r\n"
            L"  ・ほかの設定は「{settings.ok}」を押した時に反映されます\r\n"
            L"\r\n"
            L"■ キーボードショートカットを変える\r\n"
            L"  ・設定画面の「{settings.tab.shortcuts}」タブですべての操作のキーを変更できます\r\n"
            L"  ・ひとつの操作に複数のキーを登録することもできます\r\n"
            L"  ・マウスのボタンやホイール、F13～F24、メディアキーも登録できます\r\n"
            L"\r\n"
            L"■ マウスジェスチャーを変える\r\n"
            L"  ・「{settings.tab.gesture}」タブで、ジェスチャーの追加・変更・削除ができます。描くか、矢印のボタンで入れます\r\n"
            L"  ・ジェスチャーに使うボタン（右・左）、軌跡を出すかとその色も選べます\r\n"
            L"  ・右の画面（ビューアーと一覧）の右クリックメニューは初期では出ません。このタブで出すようにできます\r\n"
            L"\r\n"
            L"■ ツールバーのボタンを選ぶ・並べ替える\r\n"
            L"  ・「{settings.display}」タブの「{settings.toolbarbuttons}」の「{toolbar.edit}」を押すと、設定を保存して閉じ、編集が始まります\r\n"
            L"  ・ボタンはドラッグで動かせます。ツールバーを右クリックすると、出す・隠すを選べます（「{toolbar.reset}」もここ）\r\n"
            L"  ・終わったら「{toolbar.done}」か Esc キーを押します\r\n"},
    };
}

static void LoadEn()
{
    g_strings = {
        {L"tree.desktop",    L"Desktop"},
        {L"tree.downloads",  L"Downloads"},
        {L"tree.documents",  L"Documents"},
        {L"tree.pictures",   L"Pictures"},
        {L"tree.videos",     L"Videos"},
        {L"tree.music",      L"Music"},
        {L"tree.localdisk",  L"Local Disk"},
        {L"tree.network", L"Network"},
        {L"net.searching", L"Searching…"},
        {L"net.none", L"Nothing found"},
        {L"net.add", L"Add NAS or shared folder…"},
        {L"net.rescan", L"Search again"},
        {L"net.remove", L"Remove from list"},
        {L"net.addtitle", L"Add NAS or shared folder"},
        {L"net.prompt", L"NAS name or IP address (e.g. 192.168.1.10)"},
        {L"net.badname", L"This name can't be used"},
        {L"net.offline", L"Can't connect"},
        {L"net.denied", L"Access denied"},
        {L"list.name",       L"Name"},
        {L"list.size",       L"Size"},
        {L"list.type",       L"Type"},
        {L"list.date",       L"Modified"},
        {L"list.filter",     L"Filter"},
        {L"type.folder",     L"Folder"},
        {L"type.file",       L"File"},
        {L"type.jpeg",       L"JPEG Image"},
        {L"type.png",        L"PNG Image"},
        {L"type.svg",        L"SVG Image"},
        {L"type.psd",        L"PSD Image"},
        {L"type.gif",        L"GIF Image"},
        {L"type.bmp",        L"BMP Image"},
        {L"type.webp",       L"WebP Image"},
        {L"type.avif",       L"AVIF Image"},
        {L"type.tiff",       L"TIFF Image"},
        {L"type.ico",        L"Icon"},
        {L"type.zip",        L"ZIP Archive"},
        {L"type.7z",         L"7z Archive"},
        {L"type.rar",        L"RAR Archive"},
        {L"type.lzh",        L"LZH Archive"},
        {L"type.pdf",        L"PDF Document"},
        {L"type.epub",       L"EPUB E-book"},
        {L"ctx.fullscreen",      L"Fullscreen"},
        {L"ctx.copyimage",       L"Copy Image"},
        {L"ctx.copypath",        L"Copy Path"},
        {L"ctx.copyparentpath",  L"Copy Parent Path"},
        {L"ctx.openassoc",       L"Open with Default App"},
        {L"ctx.explorer",        L"Show in Explorer"},
        {L"ctx.addfav",          L"Add to Favorites"},
        {L"ctx.removefav",       L"Remove from Favorites"},
        {L"ctx.removehistory",   L"Remove from History"},
        {L"ui.stars",          L"Starred"},
        {L"settings.toolbarbuttons", L"Change the buttons at the top of the screen"},
        {L"toolbar.edit", L"Change..."},
        {L"corr.title", L"Image correction"},
        {L"corr.on", L"Apply correction"},
        {L"corr.own", L"Use separate settings for this book"},
        {L"corr.preset", L"Preset"},
        {L"corr.preset.custom", L"(Manual)"},
        {L"corr.preset.none", L"No correction"},
        {L"corr.preset.line", L"Sharpen faint lines"},
        {L"corr.preset.yellow", L"Yellowed book"},
        {L"corr.preset.dark", L"Dark scan"},
        {L"corr.preset.night", L"Night reading"},
        {L"corr.save", L"Save..."},
        {L"corr.savename", L"Preset name"},
        {L"corr.delete", L"Delete"},
        {L"corr.tab.basic", L"Basic"},
        {L"corr.tab.color", L"Color"},
        {L"corr.tab.tone", L"Tone"},
        {L"corr.tab.edge", L"Edges"},
        {L"corr.auto", L"Auto"},
        {L"corr.brightness", L"Brightness"},
        {L"corr.contrast", L"Contrast"},
        {L"corr.sharpen", L"Sharpen"},
        {L"corr.gray", L"Black and white"},
        {L"corr.tone", L"Color"},
        {L"corr.tone.color", L"Original"},
        {L"corr.tone.gray", L"Black and white"},
        {L"corr.tone.sepia", L"Sepia"},
        {L"corr.paper", L"Remove yellowing"},
        {L"corr.temperature", L"Temperature"},
        {L"corr.saturation", L"Saturation"},
        {L"corr.invert", L"Invert light and dark"},
        {L"corr.gamma", L"Gamma"},
        {L"corr.inblack", L"Input black"},
        {L"corr.inwhite", L"Input white"},
        {L"corr.outblack", L"Output black"},
        {L"corr.outwhite", L"Output white"},
        {L"corr.curve", L"Tone curve"},
        {L"corr.ch.all", L"All"},
        {L"corr.ch.red", L"Red"},
        {L"corr.ch.green", L"Green"},
        {L"corr.ch.blue", L"Blue"},
        {L"corr.curvereset", L"Reset curve"},
        {L"corr.curvenote", L"Click the line to add a point and drag to move it. Right-click a point to remove it. The gray shape shows the brightness distribution of the current page"},
        {L"corr.radius", L"Radius"},
        {L"corr.threshold", L"Threshold"},
        {L"corr.blur", L"Blur"},
        {L"corr.compare", L"Hold to see original"},
        {L"corr.reset", L"Reset"},
        {L"corr.close", L"Close"},
        {L"settings.correction.open", L"Open..."},
        {L"kb.correction", L"Image correction window"},
        {L"kb.correction_toggle", L"Image correction on/off"},
        {L"settings.toolbarbuttons.note", L"Hide buttons you do not use or change their order. This window closes (your changes are saved) and instructions appear on the screen"},
        {L"settings.correction.note", L"Makes faint lines, yellowed pages and dark scans easier to read. The original files are never changed"},
        {L"toolbar.help.title", L"Editing toolbar buttons"},
        {L"toolbar.help", L"• Move: drag a button with the left mouse button (to either side)\n• Hide / show: right-click the toolbar and toggle the check marks\n• Undo everything: \"Restore default buttons\" in the right-click menu\n\nWhen you are done, press the button below or the Esc key"},
        {L"toolbar.done", L"Finish editing"},
        {L"toolbar.zoomnumber", L"Zoom percentage"},
        {L"toolbar.pagenumber", L"Page number"},
        {L"toolbar.reset", L"Restore default buttons"},
        {L"toolbar.arrangetip", L"Drag to rearrange, right-click to show or hide (Esc to finish)"},
        {L"viewer.detach",     L"Detach the viewer into its own window"},
        {L"viewer.attach",     L"Put the viewer back into the main window"},
        {L"ctx.removestar",    L"Remove star"},
        {L"stars.unrated", L"Not rated"},
        {L"ctx.rate", L"Rate"},
        {L"ctx.rateclear", L"Clear Rating"},
        {L"status.ratingRemoved", L"Rating cleared"},
        {L"stars.empty",       L"Nothing here yet (rate with the stars above the viewer)"},
        {L"history.empty",     L"No history yet"},
        {L"dlg.starsclear",    L"Remove all stars?"},
        {L"ctx.removemissingstars", L"Remove missing stars (%d)"},
        {L"dlg.removemissingstars", L"Remove %d stars whose files can't be found?"},
        {L"shelf.empty",         L"This shelf has no books yet"},
        {L"shelf.books",         L"%d books"},
        {L"folder.empty",        L"This folder is empty"},
        {L"shelf.none",          L"No bookshelves yet"},
        {L"ctx.rename",          L"Rename"},
        {L"ctx.delete",          L"Delete"},
        {L"ctx.properties",      L"Properties"},
        {L"open.media", L"Images, archives, video and audio"},
        {L"open.all", L"All files"},
        {L"dlg.confirm",    L"Confirm"},
        {L"dlg.delete",     L"Delete \"%s\"?"},
        {L"dlg.settings",   L"Settings"},
        {L"status.cantplay",     L"Cannot play (place libmpv-2.dll)"},
        {L"status.cantopen",     L"Cannot open archive (7z.dll not found)"},
        {L"notice.extract",      L"Please extract the whole zip file before running karikari.\n\nWhen it is run from inside the zip, required files cannot be loaded, so archives and videos cannot be opened and settings are not kept."},
        {L"notice.missing",      L"A required file could not be loaded, so archives cannot be opened.\nPlease place it in the same folder as karikari.exe."},
        {L"status.loading",      L"Loading..."},
        {L"status.loadfailed", L"Cannot load image (corrupt or unsupported)"},
        {L"status.encrypted", L"Password-protected archives are not supported"},
        {L"status.nofiles", L"No files to show"},
        {L"status.notfound", L"File not found"},
        {L"viewer.zone.prevpage", L"Previous page"},
        {L"viewer.zone.nextpage", L"Next page"},
        {L"viewer.zone.prevbook", L"Previous archive"},
        {L"viewer.zone.nextbook", L"Next archive"},
        {L"viewer.zone.prevfolder", L"Previous folder"},
        {L"viewer.zone.nextfolder", L"Next folder"},
        {L"status.nospace", L"Not enough disk space to open the inner archive"},
        {L"nav.history",    L"History"},
        {L"nav.favorites",  L"Favorites"},
        {L"ui.folder",      L"Folder"},
        {L"ui.treetop",     L"Scroll to top"},
        {L"ui.treebottom",  L"Scroll to bottom"},
        {L"ui.treereveal",  L"Show current location"},
        {L"ui.address",     L" Address(A)"},
        {L"ui.bookshelf",   L"Bookshelf"},
        {L"ui.history",     L"History"},
        {L"ui.settings",    L"Settings"},
        {L"ui.help",        L"Help"},
        {L"nav.back",       L"Back"},
        {L"nav.forward",    L"Forward"},
        {L"nav.up",         L"Up"},
        {L"nav.simple_viewertb", L"Show viewer toolbar (simple mode)"},
        {L"nav.refresh",    L"Refresh"},
        {L"nav.list",       L"List View"},
        {L"nav.grid",       L"Grid View"},
        {L"nav.hover",      L"Hover Preview"},
        {L"nav.toggle_bars", L"Hide bars"},
        {L"nav.toggle_sidebar", L"Hide sidebar"},
        {L"nav.toggle_viewertb", L"Hide the viewer toolbar"},
        {L"nav.toggle_navbar", L"Hide navigation bar"},
        {L"nav.toggle_addressbar", L"Toggle address bar"},
        {L"menu.open",        L"Open..."},
        {L"menu.open_folder", L"Open Folder..."},
        {L"menu.simple_mode", L"Simple Mode"},
        {L"kb.fit_window",  L"Fit Window"},
        {L"kb.fit_width",   L"Fit Width"},
        {L"kb.fit_height",  L"Fit Height"},
        {L"kb.original",    L"Original Size"},
        {L"kb.zoom_in",     L"Zoom In"},
        {L"kb.zoom_out",    L"Zoom Out"},
        {L"kb.view_auto",   L"Auto"},
        {L"kb.view_single", L"Single Page"},
        {L"kb.view_spread", L"Spread"},
        {L"kb.binding",     L"Binding Direction"},
        {L"kb.rotate",      L"Rotate Right"},
        {L"kb.prev_page",      L"Previous Page"},
        {L"kb.next_page",      L"Next Page"},
        {L"kb.first_page",     L"First Page"},
        {L"kb.last_page",      L"Last Page"},
        {L"kb.prev_archive",   L"Previous Archive"},
        {L"kb.next_archive",   L"Next Archive"},
        {L"kb.nav_back",       L"Back"},
        {L"kb.nav_forward",    L"Forward"},
        {L"kb.nav_up",         L"Parent Folder"},
        {L"kb.open_item",      L"Open / Expand"},
        {L"kb.fullscreen",     L"Fullscreen"},
        {L"kb.zoom_reset",     L"Reset Zoom"},
        {L"kb.copy_image",     L"Copy Image"},
        {L"kb.rotate_ccw",     L"Rotate Left"},
        {L"kb.rename",         L"Rename"},
        {L"kb.delete_file",    L"Delete File"},
        {L"kb.play_pause",     L"Play/Pause"},
        {L"kb.refresh",        L"Refresh"},
        {L"kb.help",           L"Help"},
        {L"kb.escape",         L"Exit Fullscreen"},
        {L"kb.bookshelf",      L"Toggle Bookshelf"},
        {L"kb.history",        L"Toggle History"},
        {L"kb.stars",         L"Toggle Starred"},
        {L"kb.keep_zoom",     L"Keep Zoom"},
        {L"kb.simple_viewer_toolbar", L"Show Viewer Toolbar (Simple Mode)"},
        {L"kb.list_view",      L"List View"},
        {L"kb.grid_view",      L"Grid View"},
        {L"kb.hover_preview",  L"Hover Preview"},
        {L"kb.settings",       L"Settings"},
        {L"kb.view_cycle",     L"Cycle View Mode"},
        {L"kb.image_only",    L"Image only (Simple Mode + hide sidebar)"},
        {L"kb.page_list",     L"Thumbnail list"},
        {L"kb.search",     L"Deep filter"},
        {L"ui.search",     L"Deep filter (search subfolders)"},
        {L"search.cue",     L"Search below “%s”…"},
        {L"search.running",     L"Searching…"},
        {L"search.count",     L"%d found"},
        {L"search.limit",     L"%d found (limit)"},
        {L"ctx.searchhere",     L"Search in this folder…"},
        {L"kb.slideshow",     L"Auto page turn"},
        {L"kb.detach_viewer",  L"Detach / attach the viewer"},
        {L"kb.rate_1", L"Rate 1 Star"},
        {L"kb.rate_2", L"Rate 2 Stars"},
        {L"kb.rate_3", L"Rate 3 Stars"},
        {L"kb.rate_4", L"Rate 4 Stars"},
        {L"kb.rate_5", L"Rate 5 Stars"},
        {L"kb.slideshow_shuffle",     L"Auto page turn shuffle"},
        {L"slideshow.shuffle",     L"Shuffle (random order)"},
        {L"slideshow.interval",     L"Auto page turn interval"},
        {L"slideshow.seconds",     L"%d seconds"},
        {L"slideshow.second1",     L"%d second"},
        {L"slideshow.tip",     L"Right-click to choose the interval"},
        {L"kb.bind_ltr",       L"Left Binding"},
        {L"kb.bind_rtl",       L"Right Binding"},
        {L"ctx.addshelf",       L"Add to Bookshelf"},
        {L"ctx.removeshelf",    L"Remove from Bookshelf"},
        {L"ctx.newshelf",       L"Create New Shelf..."},
        {L"ctx.shelfascat",     L"Add Folder as Shelf"},
        {L"ctx.shelfname",      L"Create New Shelf"},
        {L"ctx.shelfprompt",    L"Enter shelf name:"},
        {L"ctx.deleteshelf",    L"Delete this shelf"},
        {L"sort.asc",           L"Ascending"},
        {L"sort.desc",          L"Descending"},
        {L"ui.clearall",        L"Clear All"},
        {L"ui.renamethis",      L"Rename"},
        {L"ui.filter",          L"Filter..."},
        {L"edit.undo", L"Undo"},
        {L"edit.cut", L"Cut"},
        {L"edit.copy", L"Copy"},
        {L"edit.paste", L"Paste"},
        {L"edit.delete", L"Delete"},
        {L"edit.selectall", L"Select All"},
        {L"drive.network",      L"Network Drive"},
        {L"drive.removable",    L"Removable Disk"},
        {L"drive.cdrom",        L"CD/DVD Drive"},
        {L"drive.local",        L"Local Disk"},
        {L"media.repeat.off",   L"Repeat: off"},
        {L"media.repeat.one",   L"Repeat: this file"},
        {L"media.repeat.next",  L"Repeat: continue with the next video or audio file"},
        {L"media.autoplay",     L"Auto Play"},
        {L"media.speed",        L"Playback Speed"},
        {L"media.volume",       L"Volume"},
        {L"dlg.bookshelfclear", L"Delete all bookshelf entries?"},
        {L"dlg.shelfdelete", L"Delete this shelf? (The files themselves are not deleted.)"},
        {L"dlg.historyclear",   L"Clear all history?"},
        {L"group.today",        L"Today"},
        {L"group.yesterday",    L"Yesterday"},
        {L"group.thisweek",     L"This Week"},
        {L"group.lastweek",     L"Last Week"},
        {L"group.older",        L"Older"},
        // Settings dialog
        {L"settings.tab.general",   L"General"},
        {L"settings.tab.shortcuts", L"Shortcuts"},
        {L"settings.nav",           L"Navigation"},
        {L"settings.wrap",          L"Loop at edges (wrap from last to first)"},
        {L"settings.spreadfirst",   L"Show first page as single in spread mode"},
        {L"settings.spreadfirst.note", L"In two-page view, only the first page (the cover) is shown on its own"},
        {L"settings.reversepage",   L"Make the right side go to the next page (page buttons and left/right screen clicks)"},
        {L"settings.clickzones",    L"Use clicks on the image"},
        {L"settings.zonemore", L"More areas (20 around the edges)"},
        {L"settings.gesture",      L"Use mouse gestures"},
        {L"settings.gesturetrail", L"Show gesture trail"},
        {L"settings.gesturecolor", L"Trail color"},
        {L"settings.gesturecolor.orange", L"Orange"},
        {L"settings.gesturecolor.green", L"Green"},
        {L"settings.gesturecolor.cyan", L"Cyan"},
        {L"settings.gesturecolor.red", L"Red"},
        {L"settings.gesturecolor.yellow", L"Yellow"},
        {L"settings.gesturecolor.system", L"Windows accent color"},
        {L"settings.viewermenu", L"Show the right-click menu in the right pane (viewer and list)"},
        {L"settings.gesturebutton", L"Gesture button"},
        {L"settings.gesturebutton.right", L"Right button"},
        {L"settings.gesturebutton.left", L"Left button (viewer only)"},
        {L"settings.gesturebutton.both", L"Right and left (left in viewer only)"},
        {L"settings.tab.gesture", L"Mouse gestures"},
        {L"settings.tab.click", L"Screen clicks"},
        {L"settings.zone.none", L"None"},
        {L"settings.zone.help", L"The image is split into areas; choose a left-click action for each area other than the center. In the center, double-click toggles fullscreen and dragging moves the image."},
        {L"settings.zone.edge", L"Size of the click areas (%). A smaller value makes the left/right and top/bottom areas narrower and the do-nothing center larger"},
        {L"settings.zone.prevbook", L"Previous archive / folder"},
        {L"settings.zone.nextbook", L"Next archive / folder"},
        {L"settings.gesture.add", L"Add"},
        {L"settings.gesture.edit", L"Edit"},
        {L"settings.gesture.remove", L"Remove"},
        {L"settings.gesture.reset", L"Reset gestures"},
        {L"settings.gesture.draw", L"Draw here by dragging with a mouse button"},
        {L"settings.gesture.clear", L"Clear"},
        {L"settings.gesture.title", L"Edit gesture"},
        {L"settings.gesture.limit", L"Up to 4 strokes. The same direction can't be drawn twice in a row"},
        {L"settings.fileload",      L"File Loading"},
        {L"settings.recursive",     L"Show images from subfolders (recursive)"},
        {L"settings.recursive.note", L"When a folder is opened, images in its subfolders are listed together with it"},
        {L"settings.media",         L"Media"},
        {L"settings.autoplay",      L"Auto-play video and audio"},
        {L"settings.perf",          L"Performance"},
        {L"settings.memsection",    L"Memory"},
        {L"settings.cache",         L"Cache memory limit (MB)"},
        {L"settings.cache.note", L"Memory limit for keeping pre-loaded images. Larger values make going back to earlier pages faster"},
        {L"settings.thumbdisksection", L"Thumbnail storage"},
        {L"settings.thumbdisk",     L"Save archive and folder covers to disk (they show faster next time)"},
        {L"settings.thumbdiskmb",   L"Limit (MB)"},
        {L"settings.thumbdiskused", L"Used: %s"},
        {L"settings.thumbdiskclear",L"Delete saved thumbnails"},
        {L"settings.thumbdisknote",  L"Over the limit, the least recently used thumbnails are deleted automatically."},
        {L"settings.thumbdiskclearconfirm", L"Delete all saved thumbnails (%s)?\n\nYour original images and archives are not deleted.\nThumbnails are created again the next time they are shown, which takes a little longer."},
        {L"settings.display",       L"Display"},
        {L"settings.uisection", L"UI"},
        {L"settings.enlarge",       L"Enlarge small images in Fit Window mode"},
        {L"settings.archivelist",   L"Show thumbnails when opening an archive"},
        {L"settings.keepzoom",      L"Keep zoom when changing pages (show the next page from where reading starts)"},
        {L"settings.keeprotation",  L"Keep image rotation within the same book or folder"},
        {L"settings.theme", L"Theme"},
        {L"settings.theme.light", L"Light"},
        {L"settings.theme.dark", L"Dark"},
        {L"settings.checkupdate", L"Check for updates at startup"},
        {L"settings.language", L"Language"},
        {L"settings.updates", L"Updates"},
        {L"notice.openfail", L"Could not open the browser. Please open this page:"},
        {L"notice.copyurl", L"Copy URL"},
        {L"settings.threshold",     L"Portrait up to (width / height)"},
        {L"settings.threshold.note", L"In Auto view, pages whose width ÷ height is at or below this value count as portrait and are shown side by side"},
        {L"settings.thumbsize",     L"Grid thumbnail size (px)"},
        {L"settings.thumbsize.note", L"Size of the images in the grid view (thumbnail list)"},
        {L"settings.previewsize",   L"Hover preview size (px)"},
        {L"settings.previewsize.note", L"When preview is on in the nav bar, the size of the preview shown when the cursor rests on an image or archive in the tree or lists"},
        {L"settings.fontsize",      L"Font size"},
        {L"settings.fontsize.note", L"Text size of the left side and the bottom: the tree, file list, history, status bar and so on"},
        {L"settings.navbarscale",      L"Navigation bar button size (%)"},
        {L"settings.navbarscale.note", L"Size of the buttons in the top row (back, forward, bookshelf, settings and so on). 50 to 100; 100 is the original size"},
        {L"settings.showaddress",   L"Show address bar"},
        {L"settings.showstatus",    L"Show status bar"},
        {L"settings.autohidetoolbar", L"Show the viewer toolbar only when the cursor is over it"},
        {L"settings.detachedtoolbar", L"Always show the toolbar in the detached viewer window"},
        {L"settings.hidefilelist", L"Hide only the file list (expand the tree)"},
        {L"settings.simplehidesidenav", L"In simple mode, also hide the small button row when the sidebar is hidden"},
        {L"settings.simplehidesidenav.note", L"Move the cursor to the very top of the window to show the row over the image"},
        {L"settings.pagegauge",       L"Show a page gauge when the cursor is at the bottom of the viewer"},
        {L"settings.pagegaugealways", L"Always show the page gauge (without covering the image)"},
        {L"settings.hidecursor",      L"Hide the cursor when the mouse is not moved over the image"},
        {L"settings.aisection", L"AI"},
        {L"settings.aiupscale", L"Enhance enlarged images with AI"},
        {L"settings.aiupscale.note", L"“waifu2x”, an upscaling AI made for manga and illustrations, redraws the image at twice the size with crisp lines and text and removes JPEG noise. It runs on this PC's GPU and never sends images anywhere. The original files are not changed. Only images shown larger than their original size are affected"},
        {L"status.ainotavailable", L"AI enhancement is not available on this PC"},
        {L"settings.starrating", L"Use star ratings (1–5)"},
        {L"settings.starrating.note", L"When on, click the stars in the toolbar to rate books and images from 1 to 5. Rated items are grouped by stars on the star screen"},
        {L"settings.action",        L"Action"},
        {L"settings.key",           L"Key"},
        {L"settings.addkey",        L"Add Input..."},
        {L"settings.removekey",     L"Remove Input"},
        {L"settings.resetkeys",     L"Reset Shortcuts"},
        {L"settings.resetall",      L"Reset All Settings"},
        {L"settings.ok",            L"OK"},
        {L"settings.cancel",        L"Cancel"},
        {L"settings.resetconfirm",  L"Reset all settings to default?"},
        {L"settings.keycapture",    L"Key Input"},
        {L"settings.keyprompt",     L"Press a key or mouse button, or turn the wheel.\n\nDouble-click, or left/right click with\nCtrl / Shift / Alt, inside this window."},
        {L"input.left", L"Left click"},
        {L"input.right", L"Right click"},
        {L"input.middle", L"Middle button"},
        {L"input.x1", L"Back button"},
        {L"input.x2", L"Forward button"},
        {L"input.wheel_up", L"Wheel up"},
        {L"input.wheel_down", L"Wheel down"},
        {L"input.tilt_left", L"Tilt left"},
        {L"input.tilt_right", L"Tilt right"},
        {L"input.mid_wheel_up", L"Middle + wheel up"},
        {L"input.mid_wheel_down", L"Middle + wheel down"},
        {L"input.dblclick", L"Double-click"},
        {L"input.gesture", L"Gesture"},
        {L"gesture.none", L"(none)"},
        {L"settings.keyprompt.gesture", L"Drag with the right button to assign a mouse gesture."},
        {L"kb.zoom_in_smooth", L"Smooth Zoom In"},
        {L"kb.zoom_out_smooth", L"Smooth Zoom Out"},
        {L"settings.keyconflict", L"This input is already assigned to the action above. Reassign it?"},
        // Help dialog
        {L"help.title",         L"Help - How to use karikari"},
        {L"help.tab.basic",     L"Basics"},
        {L"help.tab.view",      L"View Mode"},
        {L"help.tab.tree",      L"Tree View"},
        {L"help.tab.file",      L"File Operations"},
        {L"help.tab.settings",  L"Settings"},
        {L"help.tab.about",     L"About"},
        {L"help.version",       L"Version 1.0.0"},
        {L"help.subtitle",      L"Image, video & archive viewer"},
        {L"help.authorlabel",   L"Author:"},
        {L"help.authorname",    L"shimao"},
        {L"help.desclabel",     L"Description:"},
        {L"help.desc1",         L"Browse ZIP/RAR/7z archives directly. Supports spread view and video playback."},
        {L"help.desc2",         L""},
        {L"help.close",         L"Close"},
        {L"help.checkupdate",    L"Check for Updates"},
        {L"help.update.checking", L"Checking..."},
        {L"help.update.latest",  L"You are using the latest version"},
        {L"help.update.available", L"v%s is available"},
        {L"update.popup", L"A new version %s is available.\nOpen the download page?"},
        {L"help.update.error",   L"Could not check for updates"},
        {L"help.update.download", L"Download"},
        {L"help.text.basic",
            L"■ Viewing Images\r\n"
            L"  ・Select a folder or archive from the tree or file list on the left to open it\r\n"
            L"  ・Use the Left/Right arrow keys or mouse wheel to turn pages\r\n"
            L"  ・Press Home/End to jump to the first or last page\r\n"
            L"  ・“{settings.clickzones}” is on by default (toggle it with the cursor button on the viewer toolbar). The image is split into 13 areas, each with its own action\r\n"
            L"  ・Turn on “{settings.zonemore}” on the “{settings.tab.click}” tab to split the top and bottom rows into 7 and the left and right columns into top / middle / bottom, for 20 areas around the edges (the added areas start as “{settings.zone.none}”). Added areas left as “{settings.zone.none}” become part of the neighboring middle button\r\n"
            L"  ・\"Size of the click areas\" on the “{settings.tab.click}” tab makes the left/right and top/bottom areas narrower at once (5 to 25%; 19 is the default; the picture next to it shows the size)\r\n"
            L"  ・By default: left/right turn pages (left is next), the top-left/top-right corners jump to the last/first page, the top/bottom centers move to the previous/next archive or folder, the inner top areas run “{kb.image_only}” and go up to the parent folder, and the bottom row opens the bookshelf, history, thumbnail list and stars\r\n"
            L"  ・Turning on “{settings.reversepage}” swaps left and right for pages and for the first/last page\r\n"
            L"  ・You can change the action of each area other than the center in the “{settings.tab.click}” tab of the settings (double-clicking the center toggles fullscreen)\r\n"
            L"  ・Keys in this help are the defaults. Change them in Settings > {settings.tab.shortcuts}\r\n"
            L"\r\n"
            L"■ Opening Archives\r\n"
            L"  ・Supports ZIP, 7z, RAR, TAR (including tar.gz and similar), CBZ, CBR, CB7, CBT and LZH archives\r\n"
            L"  ・PDF files and image-based EPUB files open as books, just like archives\r\n"
            L"  ・While an archive is open, press Up/Down to move to the previous or next archive in the same folder\r\n"
            L"  ・When viewing a folder in fullscreen, Up/Down moves to the previous or next folder\r\n"
            L"\r\n"
            L"■ Playing Video & Audio\r\n"
            L"  ・Press Space to toggle play/pause\r\n"
            L"  ・Press the \"A\" button on the playback bar to toggle auto-play on/off\r\n"
            L"  ・The repeat button on the playback bar cycles through off, repeat this file, and continue with the next video or audio file in the same folder or archive. If “{settings.wrap}” is on, it returns to the first after the last\r\n"
            L"\r\n"
            L"■ Archive thumbnails\r\n"
            L"  ・When you open an archive, its images first appear as thumbnails on the right. Click one to show that page\r\n"
            L"  ・While viewing a page, press \"{kb.nav_up}\" (Alt+↑) to go back to the thumbnails\r\n"
            L"  ・Scroll while pressing the wheel, or use Ctrl+Wheel, to change the thumbnail size\r\n"
            L"  ・A button on the viewer toolbar toggles \"{settings.archivelist}\"\r\n"
            L"\r\n"
            L"■ Mouse gestures\r\n"
            L"  ・Over the viewer and the thumbnail list on the right, hold the right button, move, and release\r\n"
            L"  ・← {kb.nav_back}　→ {kb.nav_forward}　↑ {kb.prev_archive}　↓ {kb.next_archive}　↑↓ {kb.nav_up}　↓← {kb.last_page}　↓→ {kb.first_page}\r\n"
            L"  ・Press Esc or left-click while drawing to cancel\r\n"
            L"  ・In the \"{settings.tab.gesture}\" tab of Settings, you can change gestures or draw with the left button too\r\n"},
        {L"help.text.view",
            L"■ Spread (Two-Page) View\r\n"
            L"  ・In Auto mode, portrait images are shown as a spread, landscape images are shown alone\r\n"
            L"  ・Press 1 for Single, 2 for Spread, 3 for Auto\r\n"
            L"  ・{kb.binding} (B): switch between {kb.bind_ltr} and {kb.bind_rtl}\r\n"
            L"\r\n"
            L"■ Zoom (Enlarge / Reduce)\r\n"
            L"  ・Hold Ctrl and scroll the mouse wheel for smooth zooming\r\n"
            L"  ・You can also zoom smoothly by scrolling the wheel while pressing it down\r\n"
            L"  ・Press Ctrl+0 to reset the zoom to 100%. For actual size, use \"{kb.original}\"\r\n"
            L"  ・The lock button next to the zoom level toggles \"{settings.keepzoom}\" (right-clicking the zoom level does the same)\r\n"
            L"\r\n"
            L"■ Rotation\r\n"
            L"  ・Rotate images using the toolbar button or Ctrl+R\r\n"
            L"  ・Rotation stays when you change pages within the same book or folder (turn it off with “{settings.keeprotation}” in Settings). Images cannot be rotated while two pages are shown\r\n"
            L"\r\n"
            L"■ Fullscreen\r\n"
            L"  ・Press F11 to toggle fullscreen\r\n"
            L"  ・Press Esc to return to normal view\r\n"
            L"  ・{menu.simple_mode} (X): hides the bars and keeps only the sidebar\r\n"
            L"  ・The button on the right of the navigation bar shaped like a window with a lower pane hides only the file list and lets the tree fill the sidebar. Press it again to bring the list back. You can still turn pages while it is hidden\r\n"
            L"  ・The button next to it, shaped like a window with an upper pane, hides only the viewer toolbar. Press it again to bring it back\r\n"
            L"  ・Double-click also toggles fullscreen (areas with a screen-click action run that action instead; by default only the center toggles fullscreen)\r\n"
            L"\r\n"
            L"■ Bars\r\n"
            L"  ・In \"{settings.display}\" in Settings, you can hide the address bar and the status bar\r\n"
            L"  ・The address bar (where you can type a path to jump to it) is hidden at first. Turn on “{settings.showaddress}” to show it\r\n"
            L"  ・Turn on \"{settings.autohidetoolbar}\" there to show the toolbar only when the cursor is at the very top of the right pane; the image then fills the whole right pane\r\n"
            L"\r\n"
            L"■ Page gauge\r\n"
            L"  ・Move the cursor to the bottom of the viewer to show a gauge. Click or drag to jump to a page; a small preview and the page number appear\r\n"
            L"  ・Turn it off with “{settings.pagegauge}” in the “{settings.display}” tab of the settings\r\n"
            L"  ・Turn on “{settings.pagegaugealways}” to keep a thin gauge with the page number below the image. The image is fitted above it, so they never overlap. It is not shown for videos or when there is only one image\r\n"
            L"\r\n"
            L"■ Hiding the cursor\r\n"
            L"  ・If you do not move the mouse over the image for 3 seconds, the cursor and the click-area sign under it disappear. They come back when you move it. Clicks and the wheel still work while it is hidden\r\n"
            L"  ・Turn it off with “{settings.hidecursor}” in the “{settings.display}” tab of the settings\r\n"
            L"\r\n"
            L"■ Touch\r\n"
            L"  ・Pinch to zoom, swipe sideways for the previous/next page, and drag to move a zoomed image\r\n"
            L"\r\n"
            L"■ Auto page turn\r\n"
            L"  ・Start or stop it with the play button on the viewer toolbar or the A key. Right-click the button to choose the interval (1 to 60 seconds)\r\n"
            L"  ・Turn on \"Shuffle\" in the menu to show a random page from the current folder or archive each time (the same one may repeat, and it does not stop). Turning pages by hand keeps the normal order\r\n"
            L"  ・Turning a page yourself keeps it running and restarts the wait. At the end of a book it follows “{settings.wrap}” (stops when off)\r\n"
            L"  ・It waits on video and audio pages and while a thumbnail list is shown\r\n"
            L"\r\n"
            L"■ {corr.title}\r\n"
            L"  ・Press E, or “{settings.correction.open}” at “{corr.title}” in the “{settings.display}” settings, to open the window. You can turn pages while it is open, and changes show right away. The original files are never changed\r\n"
            L"  ・Choose the closest “{corr.preset}” and adjust it with the sliders. Right-click a slider to return it to its initial value. “{corr.save}” keeps your own settings\r\n"
            L"  ・Shift+E turns correction on and off. With “{corr.own}”, the values for that book are remembered separately\r\n"
            L"  ・The toolbar button is hidden at first (show it by editing the toolbar). Videos and thumbnails are not affected\r\n"
            L"\r\n"
            L"■ {settings.aiupscale}\r\n"
            L"  ・The AI is “waifu2x”. Trained on many illustrations, it redraws an image at twice the width and height, sharpens blurry lines and text, and removes JPEG noise. It is made for manga and illustrations; photos may lose fine texture\r\n"
            L"  ・Only images shown larger than their original size are affected. For small images, turn on “{settings.enlarge}” or zoom in. Images larger than the screen are shown reduced, so they do not change\r\n"
            L"  ・The normal image appears first and is replaced when the result is ready. It runs on this PC's GPU, and nothing is sent over the internet. A GPU that supports Vulkan is required. The original files are not changed\r\n"
            L"  ・It does not affect PDFs, videos, animated images, images with transparency, or images over about 4.2 megapixels. Assign a key in “{settings.tab.shortcuts}” in the settings to compare on and off\r\n"
            L"\r\n"
            L"■ Detach / attach the viewer\r\n"
            L"  ・The button at the right end of the viewer toolbar detaches the viewer into its own window. Close that window to put it back. In that window, the toolbar appears only when you move the cursor to the top. Turn on “{settings.detachedtoolbar}” in the “{settings.display}” tab of the settings to keep it visible (except for videos and in full screen)\r\n"},
        {L"help.text.tree",
            L"■ Four Modes\r\n"
            L"  ・Normal Mode: Shows favorites, frequently used folders, and drives\r\n"
            L"  ・Bookshelf Mode: Shows only the archives and folders you have registered\r\n"
            L"    You can create shelves to organize them\r\n"
            L"  ・History Mode: Lists previously opened archives, videos and audio, newest first\r\n"
            L"  ・Star Mode: Lists the items you have rated, grouped by stars\r\n"
            L"  ・In simple mode, the small buttons above the tree switch modes, open settings, and can show the viewer toolbar\r\n"
            L"  ・In simple mode with the sidebar hidden, the small button row can be hidden too (settings). Move the cursor to the top of the window to show it\r\n"
            L"  ・⤒ {ui.treetop}　○ {ui.treereveal}　⤓ {ui.treebottom}\r\n"
            L"\r\n"
            L"■ Favorites\r\n"
            L"  ・Right-click a folder or archive and select \"{ctx.addfav}\"\r\n"
            L"  ・To remove one, right-click and select \"{ctx.removefav}\" (the file itself is kept)\r\n"
            L"\r\n"
            L"■ Bookshelf\r\n"
            L"  ・Right-click and select \"{ctx.addshelf}\" to add an item to a shelf\r\n"
            L"  ・Right-click a folder and select \"{ctx.shelfascat}\" to add\r\n"
            L"    the folders, archives and images inside at once\r\n"
            L"  ・A shelf made this way follows the folder: when its contents change, the shelf is updated the next time it is shown\r\n"
            L"\r\n"
            L"■ Stars (1–5) and the star screen\r\n"
            L"  ・Point at the five stars on the viewer toolbar and click to rate the image, video or book you are viewing\r\n"
            L"    (for an archive or PDF, the whole archive is rated. Ctrl+1 to 5 and right-click, “{ctx.rate}” do the same)\r\n"
            L"  ・Click the same number again to clear it\r\n"
            L"  ・The ★ button on the navigation bar shows the star screen: one shelf for each number of stars, just like the bookshelf. Click an item to open it where it is\r\n"
            L"  ・Turn off “{settings.starrating}” in the “{settings.display}” tab of the settings to hide the rating buttons. Your ratings are kept\r\n"
            L"\r\n"
            L"■ NAS and other PCs (network)\r\n"
            L"  ・Open “{tree.network}” below the drives in the tree to list the NAS devices and PCs on your network (it can take about 30 seconds to find them all)\r\n"
            L"  ・If yours is not listed, click “{net.add}” and enter its name or IP address. To remove it, right-click and select “{net.remove}”\r\n"
            L"  ・If a password is needed, Windows asks for it. It is not saved in karikari's settings\r\n"
            L"  ・If you see “{net.offline}”, collapse the item and expand it again to retry\r\n"
            L"\r\n"
            L"■ Filtering the Tree\r\n"
            L"  ・Type in the box in the header row to keep only items whose names contain the text\r\n"
            L"  ・Normal Mode: Searches inside open folders (not inside closed folders)\r\n"
            L"  ・Bookshelf Mode: Searches all your shelves and the books in them\r\n"
            L"  ・Matches are shown in bold. Clear the box to go back\r\n"
            L"  ・Switching modes clears the box\r\n"},
        {L"help.text.file",
            L"■ File List Display\r\n"
            L"  ・Use the buttons at the top to switch between List view and Grid (thumbnail) view\r\n"
            L"  ・In Grid view, use Ctrl+wheel, or turn the wheel while pressing it, to change the thumbnail size\r\n"
            L"  ・{nav.hover} (P): shows a preview when you point at an image or archive\r\n"
            L"\r\n"
            L"■ Renaming\r\n"
            L"  ・Select a file or folder and press F2 to edit the name in place\r\n"
            L"\r\n"
            L"■ Deleting Files\r\n"
            L"  ・Press Delete or use the right-click menu to delete\r\n"
            L"  ・Deleted files go to the Recycle Bin. Where it is not available (e.g. network drives),\r\n"
            L"    you are asked before permanent deletion\r\n"
            L"\r\n"
            L"■ Filtering Files\r\n"
            L"  ・Type in the input field above the file list to show only files\r\n"
            L"    whose names match\r\n"
            L"\r\n"
            L"■ Search subfolders (Deep filter)\r\n"
            L"  ・Press the magnifier button to the right of the tree filter box (Ctrl+Shift+F) to make the box search deeply. Press it again to go back\r\n"
            L"  ・Type part of a name and press Enter to go through every folder below the folder selected in the tree (it does not look inside archives)\r\n"
            L"  ・The tree then shows only the path to that folder and the folders, archives, images and videos whose names match, in bold\r\n"
            L"  ・Click a row to open it as in the normal tree (an image opens its folder and shows the image)\r\n"
            L"  ・Right-click a folder and choose “Search in this folder…” to search from there\r\n"
            L"  ・Words separated by spaces must all be in the name. Esc stops; clearing the box brings the tree back\r\n"},
        {L"help.text.settings",
            L"  ・Language and theme ({settings.theme.light} / {settings.theme.dark}) switch as soon as you pick them\r\n"
            L"    and are saved when you press \"{settings.ok}\"\r\n"
            L"  ・Other settings take effect when you press \"{settings.ok}\"\r\n"
            L"\r\n"
            L"■ Changing Keyboard Shortcuts\r\n"
            L"  ・Customize all action keys in the \"{settings.tab.shortcuts}\" tab of the settings screen\r\n"
            L"  ・You can assign multiple keys to a single action\r\n"
            L"  ・Mouse buttons, wheel, F13-F24 and media keys can also be assigned\r\n"
            L"\r\n"
            L"■ Change mouse gestures\r\n"
            L"  ・Add, edit and remove gestures in the \"{settings.tab.gesture}\" tab. Draw them or use the arrow buttons\r\n"
            L"  ・You can also choose the button (right or left), whether to show the trail, and its color\r\n"
            L"  ・The right-click menu in the right pane (viewer and list) is off by default. You can turn it on in this tab\r\n"
            L"\r\n"
            L"■ Choosing and rearranging toolbar buttons\r\n"
            L"  ・Press “{toolbar.edit}” at “{settings.toolbarbuttons}” in the “{settings.display}” tab. The settings are saved and closed, and editing starts\r\n"
            L"  ・Drag buttons to move them. Right-click a toolbar to show or hide buttons (“{toolbar.reset}” is there too)\r\n"
            L"  ・When you are done, press “{toolbar.done}” or the Esc key\r\n"},
    };
}

static void LoadZhCN()
{
    g_strings = {
        {L"tree.desktop",    L"桌面"},
        {L"tree.downloads",  L"下载"},
        {L"tree.documents",  L"文档"},
        {L"tree.pictures",   L"图片"},
        {L"tree.videos",     L"视频"},
        {L"tree.music",      L"音乐"},
        {L"tree.localdisk",  L"本地磁盘"},
        {L"tree.network", L"网络"},
        {L"net.searching", L"正在搜索…"},
        {L"net.none", L"未找到"},
        {L"net.add", L"添加 NAS 或共享文件夹…"},
        {L"net.rescan", L"重新搜索"},
        {L"net.remove", L"从列表中移除"},
        {L"net.addtitle", L"添加 NAS 或共享文件夹"},
        {L"net.prompt", L"NAS 名称或 IP 地址（例如 192.168.1.10）"},
        {L"net.badname", L"无法使用此名称"},
        {L"net.offline", L"无法连接"},
        {L"net.denied", L"无法访问"},
        {L"list.name",       L"名称"},
        {L"list.size",       L"大小"},
        {L"list.type",       L"类型"},
        {L"list.date",       L"修改日期"},
        {L"list.filter",     L"筛选"},
        {L"type.folder",     L"文件夹"},
        {L"type.file",       L"文件"},
        {L"type.jpeg",       L"JPEG 图片"},
        {L"type.png",        L"PNG 图片"},
        {L"type.svg",        L"SVG 图片"},
        {L"type.psd",        L"PSD 图片"},
        {L"type.gif",        L"GIF 图片"},
        {L"type.bmp",        L"BMP 图片"},
        {L"type.webp",       L"WebP 图片"},
        {L"type.avif",       L"AVIF 图片"},
        {L"type.tiff",       L"TIFF 图片"},
        {L"type.ico",        L"图标"},
        {L"type.zip",        L"ZIP 压缩包"},
        {L"type.7z",         L"7z 压缩包"},
        {L"type.rar",        L"RAR 压缩包"},
        {L"type.lzh",        L"LZH 压缩包"},
        {L"type.pdf",        L"PDF 文档"},
        {L"type.epub",       L"EPUB 电子书"},
        {L"ctx.fullscreen",      L"全屏"},
        {L"ctx.copyimage",       L"复制图片"},
        {L"ctx.copypath",        L"复制路径"},
        {L"ctx.copyparentpath",  L"复制上级文件夹路径"},
        {L"ctx.openassoc",       L"用默认程序打开"},
        {L"ctx.explorer",        L"在资源管理器中显示"},
        {L"ctx.addfav",          L"添加到收藏夹"},
        {L"ctx.removefav",       L"从收藏夹移除"},
        {L"ctx.removehistory",   L"从历史记录中删除"},
        {L"ui.stars",          L"星标"},
        {L"settings.toolbarbuttons", L"更改画面上方的按钮"},
        {L"toolbar.edit", L"更改..."},
        {L"corr.title", L"图像校正"},
        {L"corr.on", L"启用校正"},
        {L"corr.own", L"仅对本书使用单独设置"},
        {L"corr.preset", L"预设"},
        {L"corr.preset.custom", L"（手动调整）"},
        {L"corr.preset.none", L"不校正"},
        {L"corr.preset.line", L"让浅线条更清晰"},
        {L"corr.preset.yellow", L"发黄的书"},
        {L"corr.preset.dark", L"偏暗的扫描"},
        {L"corr.preset.night", L"夜间阅读"},
        {L"corr.save", L"保存..."},
        {L"corr.savename", L"预设名称"},
        {L"corr.delete", L"删除"},
        {L"corr.tab.basic", L"基本"},
        {L"corr.tab.color", L"颜色"},
        {L"corr.tab.tone", L"明暗"},
        {L"corr.tab.edge", L"轮廓"},
        {L"corr.auto", L"自动校正"},
        {L"corr.brightness", L"亮度"},
        {L"corr.contrast", L"对比度"},
        {L"corr.sharpen", L"锐化"},
        {L"corr.gray", L"转为黑白"},
        {L"corr.tone", L"颜色"},
        {L"corr.tone.color", L"原样"},
        {L"corr.tone.gray", L"黑白"},
        {L"corr.tone.sepia", L"棕褐色"},
        {L"corr.paper", L"去除发黄"},
        {L"corr.temperature", L"色温"},
        {L"corr.saturation", L"饱和度"},
        {L"corr.invert", L"反转明暗"},
        {L"corr.gamma", L"伽马"},
        {L"corr.inblack", L"输入黑点"},
        {L"corr.inwhite", L"输入白点"},
        {L"corr.outblack", L"输出黑点"},
        {L"corr.outwhite", L"输出白点"},
        {L"corr.curve", L"色调曲线"},
        {L"corr.ch.all", L"全部"},
        {L"corr.ch.red", L"红"},
        {L"corr.ch.green", L"绿"},
        {L"corr.ch.blue", L"蓝"},
        {L"corr.curvereset", L"重置曲线"},
        {L"corr.curvenote", L"点击线条可添加点，拖动可移动，右键点击可删除。灰色图形是当前页面的亮度分布"},
        {L"corr.radius", L"半径"},
        {L"corr.threshold", L"阈值"},
        {L"corr.blur", L"模糊"},
        {L"corr.compare", L"按住查看原图"},
        {L"corr.reset", L"还原"},
        {L"corr.close", L"关闭"},
        {L"settings.correction.open", L"打开..."},
        {L"kb.correction", L"图像校正窗口"},
        {L"kb.correction_toggle", L"图像校正开/关"},
        {L"settings.toolbarbuttons.note", L"可以隐藏不用的按钮，或调整顺序。点击后本设置窗口会关闭（已更改的设置会保存），画面上会显示操作方法"},
        {L"settings.correction.note", L"让浅淡的线条、泛黄的页面和偏暗的扫描件更易看清。不会改动原文件"},
        {L"toolbar.help.title", L"正在编辑工具栏按钮"},
        {L"toolbar.help", L"・移动：按住左键拖动按钮（可移到左右任一侧）\n・隐藏 / 显示：右键单击工具栏，切换勾选\n・恢复原状：右键菜单中的“恢复默认按钮”\n\n完成后，请按下方按钮或 Esc 键"},
        {L"toolbar.done", L"结束编辑"},
        {L"toolbar.zoomnumber", L"缩放比例数字"},
        {L"toolbar.pagenumber", L"页码显示"},
        {L"toolbar.reset", L"恢复默认按钮"},
        {L"toolbar.arrangetip", L"拖动以重新排列，右键选择显示或隐藏（按 Esc 结束）"},
        {L"viewer.detach",     L"将查看器分离到单独的窗口"},
        {L"viewer.attach",     L"将查看器放回主窗口"},
        {L"ctx.removestar",    L"取消星标"},
        {L"stars.unrated", L"未评分"},
        {L"ctx.rate", L"评分"},
        {L"ctx.rateclear", L"清除评分"},
        {L"status.ratingRemoved", L"已清除评分"},
        {L"stars.empty",       L"还没有项目（可用查看器上方的星星评分）"},
        {L"history.empty",     L"还没有历史记录"},
        {L"dlg.starsclear",    L"确定取消所有星标吗？"},
        {L"ctx.removemissingstars", L"取消找不到的星标（%d 个）"},
        {L"dlg.removemissingstars", L"确定取消 %d 个找不到文件的星标吗？"},
        {L"shelf.empty",         L"此书架还没有书"},
        {L"shelf.books",         L"%d本"},
        {L"folder.empty",        L"此文件夹为空"},
        {L"shelf.none",          L"还没有书架"},
        {L"ctx.rename",          L"重命名"},
        {L"ctx.delete",          L"删除"},
        {L"ctx.properties",      L"属性"},
        {L"open.media", L"图片、压缩包、视频和音频"},
        {L"open.all", L"所有文件"},
        {L"dlg.confirm",    L"确认"},
        {L"dlg.delete",     L"确定删除“%s”吗？"},
        {L"dlg.settings",   L"设置"},
        {L"status.cantplay",     L"无法播放（请放置 libmpv-2.dll）"},
        {L"status.cantopen",     L"无法打开压缩包（未找到 7z.dll 或格式不支持）"},
        {L"notice.extract",      L"请先完整解压 zip 文件，然后再运行。\n\n如果直接从 zip 中运行，将无法加载所需文件，无法打开压缩包和视频，设置也不会保留。"},
        {L"notice.missing",      L"无法加载所需文件，无法打开压缩包。\n请将其放在与 karikari.exe 相同的文件夹中。"},
        {L"status.loading",      L"加载中..."},
        {L"status.loadfailed", L"无法加载图片（已损坏或格式不支持）"},
        {L"status.encrypted", L"不支持带密码的压缩包"},
        {L"status.nofiles", L"没有可显示的文件"},
        {L"status.notfound", L"找不到文件"},
        {L"viewer.zone.prevpage", L"上一页"},
        {L"viewer.zone.nextpage", L"下一页"},
        {L"viewer.zone.prevbook", L"上一个压缩包"},
        {L"viewer.zone.nextbook", L"下一个压缩包"},
        {L"viewer.zone.prevfolder", L"上一个文件夹"},
        {L"viewer.zone.nextfolder", L"下一个文件夹"},
        {L"status.nospace", L"磁盘空间不足，无法打开内部压缩包"},
        {L"nav.history",    L"历史"},
        {L"nav.favorites",  L"收藏夹"},
        {L"ui.folder",      L"文件夹"},
        {L"ui.treetop",     L"滚动到顶部"},
        {L"ui.treebottom",  L"滚动到底部"},
        {L"ui.treereveal",  L"显示当前位置"},
        {L"ui.address",     L" 地址(A)"},
        {L"ui.bookshelf",   L"书架"},
        {L"ui.history",     L"历史"},
        {L"ui.settings",    L"设置"},
        {L"ui.help",        L"帮助"},
        {L"nav.back",       L"后退"},
        {L"nav.forward",    L"前进"},
        {L"nav.up",         L"上级"},
        {L"nav.simple_viewertb", L"显示查看器工具栏（简洁模式）"},
        {L"nav.refresh",    L"刷新"},
        {L"nav.list",       L"列表视图"},
        {L"nav.grid",       L"网格视图"},
        {L"nav.hover",      L"悬停预览"},
        {L"nav.toggle_bars", L"隐藏各栏"},
        {L"nav.toggle_sidebar", L"隐藏侧边栏"},
        {L"nav.toggle_viewertb", L"隐藏查看器工具栏"},
        {L"nav.toggle_navbar", L"隐藏导航栏"},
        {L"nav.toggle_addressbar", L"切换地址栏"},
        {L"menu.open",        L"打开..."},
        {L"menu.open_folder", L"打开文件夹..."},
        {L"menu.simple_mode", L"简洁模式"},
        {L"kb.fit_window",  L"适应窗口"},
        {L"kb.fit_width",   L"适应宽度"},
        {L"kb.fit_height",  L"适应高度"},
        {L"kb.original",    L"原始大小"},
        {L"kb.zoom_in",     L"放大"},
        {L"kb.zoom_out",    L"缩小"},
        {L"kb.view_auto",   L"自动"},
        {L"kb.view_single", L"单页"},
        {L"kb.view_spread", L"双页"},
        {L"kb.binding",     L"装订方向"},
        {L"kb.rotate",      L"顺时针旋转"},
        {L"kb.prev_page",      L"上一页"},
        {L"kb.next_page",      L"下一页"},
        {L"kb.first_page",     L"第一页"},
        {L"kb.last_page",      L"最后一页"},
        {L"kb.prev_archive",   L"上一书库"},
        {L"kb.next_archive",   L"下一书库"},
        {L"kb.nav_back",       L"后退"},
        {L"kb.nav_forward",    L"前进"},
        {L"kb.nav_up",         L"上级文件夹"},
        {L"kb.open_item",      L"打开/展开"},
        {L"kb.fullscreen",     L"全屏切换"},
        {L"kb.zoom_reset",     L"重置缩放"},
        {L"kb.copy_image",     L"复制图像"},
        {L"kb.rotate_ccw",     L"逆时针旋转"},
        {L"kb.rename",         L"重命名"},
        {L"kb.delete_file",    L"删除文件"},
        {L"kb.play_pause",     L"播放/暂停"},
        {L"kb.refresh",        L"刷新"},
        {L"kb.help",           L"帮助"},
        {L"kb.escape",         L"退出全屏"},
        {L"kb.bookshelf",      L"切换书架"},
        {L"kb.history",        L"切换历史"},
        {L"kb.stars",         L"切换星标"},
        {L"kb.keep_zoom",     L"保持缩放"},
        {L"kb.simple_viewer_toolbar", L"显示查看器工具栏（简洁模式）"},
        {L"kb.list_view",      L"列表视图"},
        {L"kb.grid_view",      L"网格视图"},
        {L"kb.hover_preview",  L"悬停预览"},
        {L"kb.settings",       L"设置"},
        {L"kb.view_cycle",     L"切换视图模式"},
        {L"kb.image_only",    L"仅显示图片（简洁模式＋隐藏侧边栏）"},
        {L"kb.page_list",     L"缩略图列表"},
        {L"kb.search",     L"深度筛选"},
        {L"ui.search",     L"深度筛选（搜索子文件夹）"},
        {L"search.cue",     L"在「%s」下深度搜索…"},
        {L"search.running",     L"搜索中…"},
        {L"search.count",     L"%d 个"},
        {L"search.limit",     L"%d 个（上限）"},
        {L"ctx.searchhere",     L"在此文件夹中搜索…"},
        {L"kb.slideshow",     L"自动翻页"},
        {L"kb.detach_viewer",  L"分离/放回查看器"},
        {L"kb.rate_1", L"评 1 星/取消"},
        {L"kb.rate_2", L"评 2 星/取消"},
        {L"kb.rate_3", L"评 3 星/取消"},
        {L"kb.rate_4", L"评 4 星/取消"},
        {L"kb.rate_5", L"评 5 星/取消"},
        {L"kb.slideshow_shuffle",     L"自动翻页随机播放"},
        {L"slideshow.shuffle",     L"随机播放"},
        {L"slideshow.interval",     L"自动翻页间隔"},
        {L"slideshow.seconds",     L"%d 秒"},
        {L"slideshow.second1",     L"%d 秒"},
        {L"slideshow.tip",     L"右键可选择间隔"},
        {L"kb.bind_ltr",       L"左装订"},
        {L"kb.bind_rtl",       L"右装订"},
        {L"ctx.addshelf",       L"添加到书架"},
        {L"ctx.removeshelf",    L"从书架移除"},
        {L"ctx.newshelf",       L"创建新书架..."},
        {L"ctx.shelfascat",     L"将文件夹添加为书架"},
        {L"ctx.shelfname",      L"创建新书架"},
        {L"ctx.shelfprompt",    L"请输入书架名称:"},
        {L"ctx.deleteshelf",    L"删除此书架"},
        {L"sort.asc",           L"升序"},
        {L"sort.desc",          L"降序"},
        {L"ui.clearall",        L"全部删除"},
        {L"ui.renamethis",      L"重命名"},
        {L"ui.filter",          L"筛选..."},
        {L"edit.undo", L"撤销"},
        {L"edit.cut", L"剪切"},
        {L"edit.copy", L"复制"},
        {L"edit.paste", L"粘贴"},
        {L"edit.delete", L"删除"},
        {L"edit.selectall", L"全选"},
        {L"drive.network",      L"网络驱动器"},
        {L"drive.removable",    L"可移动磁盘"},
        {L"drive.cdrom",        L"CD/DVD 驱动器"},
        {L"drive.local",        L"本地磁盘"},
        {L"media.repeat.off",   L"重复：关"},
        {L"media.repeat.one",   L"重复：单个文件"},
        {L"media.repeat.next",  L"重复：继续播放下一个视频或音频"},
        {L"media.autoplay",     L"自动播放"},
        {L"media.speed",        L"播放速度"},
        {L"media.volume",       L"音量"},
        {L"dlg.bookshelfclear", L"确定删除所有书架记录吗？"},
        {L"dlg.shelfdelete", L"要删除这个书架吗？（文件本身不会被删除）"},
        {L"dlg.historyclear",   L"确定清除所有历史记录吗？"},
        {L"group.today",        L"今天"},
        {L"group.yesterday",    L"昨天"},
        {L"group.thisweek",     L"本周"},
        {L"group.lastweek",     L"上周"},
        {L"group.older",        L"更早"},
        // 设置对话框
        {L"settings.tab.general",   L"常规"},
        {L"settings.tab.shortcuts", L"快捷键"},
        {L"settings.nav",           L"导航"},
        {L"settings.wrap",          L"循环到开头"},
        {L"settings.spreadfirst",   L"双页首页单独显示"},
        {L"settings.spreadfirst.note", L"双页显示时，只有第 1 页（封面）单独显示"},
        {L"settings.reversepage",   L"翻页按钮和屏幕点击的左右以右侧为下一页"},
        {L"settings.clickzones",    L"通过点击图片进行操作"},
        {L"settings.zonemore", L"增加区域（四周 20 个）"},
        {L"settings.gesture",      L"使用鼠标手势"},
        {L"settings.gesturetrail", L"显示手势轨迹"},
        {L"settings.gesturecolor", L"轨迹颜色"},
        {L"settings.gesturecolor.orange", L"橙色"},
        {L"settings.gesturecolor.green", L"绿色"},
        {L"settings.gesturecolor.cyan", L"青色"},
        {L"settings.gesturecolor.red", L"红色"},
        {L"settings.gesturecolor.yellow", L"黄色"},
        {L"settings.gesturecolor.system", L"Windows 强调色"},
        {L"settings.viewermenu", L"在右侧（查看器和列表）显示右键菜单"},
        {L"settings.gesturebutton", L"手势按键"},
        {L"settings.gesturebutton.right", L"右键"},
        {L"settings.gesturebutton.left", L"左键（仅查看器）"},
        {L"settings.gesturebutton.both", L"右键和左键（左键仅查看器）"},
        {L"settings.tab.gesture", L"鼠标手势"},
        {L"settings.tab.click", L"屏幕点击操作"},
        {L"settings.zone.none", L"无"},
        {L"settings.zone.help", L"图片分为若干区域，可为中间以外的每个区域分别选择左键点击的操作。中间区域双击切换全屏，拖动可移动图片。"},
        {L"settings.zone.edge", L"操作区域的大小（%）。数值越小，左右和上下的操作区域越窄，中间不做任何操作的区域越大"},
        {L"settings.zone.prevbook", L"上一个压缩包・文件夹"},
        {L"settings.zone.nextbook", L"下一个压缩包・文件夹"},
        {L"settings.gesture.add", L"添加"},
        {L"settings.gesture.edit", L"修改"},
        {L"settings.gesture.remove", L"删除"},
        {L"settings.gesture.reset", L"恢复默认手势"},
        {L"settings.gesture.draw", L"在此按住鼠标按键拖动来绘制"},
        {L"settings.gesture.clear", L"清除"},
        {L"settings.gesture.title", L"编辑手势"},
        {L"settings.gesture.limit", L"最多 4 笔。不能连续两次画同一方向"},
        {L"settings.fileload",      L"文件加载"},
        {L"settings.recursive",     L"显示子文件夹图片"},
        {L"settings.recursive.note", L"打开文件夹时，其中子文件夹里的图片也一起列出"},
        {L"settings.media",         L"媒体"},
        {L"settings.autoplay",      L"自动播放"},
        {L"settings.perf",          L"性能"},
        {L"settings.memsection",    L"内存"},
        {L"settings.cache",         L"缓存上限"},
        {L"settings.cache.note", L"保存预读图片的内存上限。越大，返回之前的页面时显示越快"},
        {L"settings.thumbdisksection", L"缩略图保存"},
        {L"settings.thumbdisk",     L"将压缩包和文件夹封面保存到磁盘（下次显示更快）"},
        {L"settings.thumbdiskmb",   L"上限 (MB)"},
        {L"settings.thumbdiskused", L"已用：%s"},
        {L"settings.thumbdiskclear",L"删除已保存的缩略图"},
        {L"settings.thumbdisknote",  L"超出上限时，会自动从最久未使用的开始删除。"},
        {L"settings.thumbdiskclearconfirm", L"要删除所有已保存的缩略图（%s）吗？\n\n原始图片和压缩包不会被删除。\n下次显示时会重新生成缩略图（届时会稍慢一些）。"},
        {L"settings.display",       L"显示"},
        {L"settings.uisection", L"界面显示"},
        {L"settings.enlarge",       L"“适应窗口”时也放大小图片"},
        {L"settings.archivelist",   L"打开压缩包时显示缩略图列表"},
        {L"settings.keepzoom",      L"翻页时保持缩放（下一页从阅读起点显示）"},
        {L"settings.keeprotation",  L"在同一本书或文件夹内保持图片旋转"},
        {L"settings.theme", L"主题"},
        {L"settings.theme.light", L"浅色"},
        {L"settings.theme.dark", L"深色"},
        {L"settings.checkupdate", L"启动时检查更新"},
        {L"settings.language", L"语言"},
        {L"settings.updates", L"更新"},
        {L"notice.openfail", L"无法打开浏览器。请打开以下页面："},
        {L"notice.copyurl", L"复制网址"},
        {L"settings.threshold",     L"视为竖图的宽高比上限"},
        {L"settings.threshold.note", L"显示为“自动”时，宽÷高不大于此值的页面视为纵向，并排成双页显示"},
        {L"settings.thumbsize",     L"网格缩略图大小"},
        {L"settings.thumbsize.note", L"网格显示（缩略图列表）中图片的大小"},
        {L"settings.previewsize",   L"悬停预览大小"},
        {L"settings.previewsize.note", L"导航栏的预览打开时，将光标停在树或列表中的图片、压缩包上所显示预览的大小"},
        {L"settings.fontsize",      L"字体大小"},
        {L"settings.fontsize.note", L"树、文件列表、历史记录、状态栏等左侧和下方文字的大小"},
        {L"settings.navbarscale",      L"导航栏按钮大小 (%)"},
        {L"settings.navbarscale.note", L"最上方一行（后退、前进、书架、设置等）按钮的大小。50〜100，100 为原始大小"},
        {L"settings.showaddress",   L"显示地址栏"},
        {L"settings.showstatus",    L"显示状态栏"},
        {L"settings.autohidetoolbar", L"仅在光标移到查看器工具栏上时显示"},
        {L"settings.detachedtoolbar", L"在分离的窗口中也始终显示工具栏"},
        {L"settings.hidefilelist", L"仅隐藏文件列表（扩大文件夹树）"},
        {L"settings.simplehidesidenav", L"简洁模式下隐藏侧边栏时，也隐藏上方的小按钮行"},
        {L"settings.simplehidesidenav.note", L"将光标移到窗口最上方时，在图像上显示该行"},
        {L"settings.pagegauge",       L"光标移到查看器底部时显示页面进度条"},
        {L"settings.pagegaugealways", L"始终显示页面进度条（不遮挡图像）"},
        {L"settings.hidecursor",      L"鼠标在图像上不动时隐藏光标"},
        {L"settings.aisection", L"AI"},
        {L"settings.aiupscale", L"用 AI 提高放大显示图片的画质"},
        {L"settings.aiupscale.note", L"由面向漫画和插画的放大 AI“waifu2x”将图片重绘为长宽各 2 倍，使线条和文字更清晰，并去除 JPEG 噪点。在本机 GPU 上处理，不会向外发送图片。不会改动原文件。仅对以大于原始尺寸显示的图片有效"},
        {L"status.ainotavailable", L"此电脑无法使用 AI 画质增强"},
        {L"settings.starrating", L"使用 5 级星级评分"},
        {L"settings.starrating.note", L"开启后，点击工具栏上的星星即可为书籍和图像评 ★1〜5。已评分的项目会按星级排列在★画面中"},
        {L"settings.action",        L"操作"},
        {L"settings.key",           L"按键"},
        {L"settings.addkey",        L"添加操作..."},
        {L"settings.removekey",     L"删除操作"},
        {L"settings.resetkeys",     L"重置快捷键"},
        {L"settings.resetall",      L"重置所有设置"},
        {L"settings.ok",            L"确定"},
        {L"settings.cancel",        L"取消"},
        {L"settings.resetconfirm",  L"恢复所有默认设置？"},
        {L"settings.keycapture",    L"按键输入"},
        {L"settings.keyprompt",     L"请按键、鼠标按键或滚动滚轮。\n\n双击以及按住 Ctrl / Shift / Alt 的左/右键单击\n请在此窗口内进行。"},
        {L"input.left", L"左键单击"},
        {L"input.right", L"右键单击"},
        {L"input.middle", L"中键"},
        {L"input.x1", L"侧键(后退)"},
        {L"input.x2", L"侧键(前进)"},
        {L"input.wheel_up", L"滚轮向上"},
        {L"input.wheel_down", L"滚轮向下"},
        {L"input.tilt_left", L"滚轮左倾"},
        {L"input.tilt_right", L"滚轮右倾"},
        {L"input.mid_wheel_up", L"中键+滚轮上"},
        {L"input.mid_wheel_down", L"中键+滚轮下"},
        {L"input.dblclick", L"双击"},
        {L"input.gesture", L"手势"},
        {L"gesture.none", L"（无）"},
        {L"settings.keyprompt.gesture", L"按住右键拖动即可登记为鼠标手势。"},
        {L"kb.zoom_in_smooth", L"平滑放大"},
        {L"kb.zoom_out_smooth", L"平滑缩小"},
        {L"settings.keyconflict", L"此输入已分配给上述操作。是否重新分配？"},
        // 帮助对话框
        {L"help.title",         L"帮助 - karikari 使用方法"},
        {L"help.tab.basic",     L"基本操作"},
        {L"help.tab.view",      L"显示模式"},
        {L"help.tab.tree",      L"树形视图"},
        {L"help.tab.file",      L"文件操作"},
        {L"help.tab.settings",  L"设置"},
        {L"help.tab.about",     L"关于"},
        {L"help.version",       L"版本 1.0.0"},
        {L"help.subtitle",      L"图片・视频・压缩包查看器"},
        {L"help.authorlabel",   L"作者:"},
        {L"help.authorname",    L"shimao"},
        {L"help.desclabel",     L"说明:"},
        {L"help.desc1",         L"直接浏览 ZIP/RAR/7z 压缩包。支持跨页显示和视频播放。"},
        {L"help.desc2",         L""},
        {L"help.close",         L"关闭"},
        {L"help.checkupdate",    L"检查更新"},
        {L"help.update.checking", L"检查中..."},
        {L"help.update.latest",  L"已是最新版本"},
        {L"help.update.available", L"v%s 可用"},
        {L"update.popup", L"有新版本 %s 可用。\n要打开下载页面吗？"},
        {L"help.update.error",   L"无法检查更新"},
        {L"help.update.download", L"下载"},
        {L"help.text.basic",
            L"■ 查看图片\r\n"
            L"  ・从左侧的树形视图或文件列表中选择文件夹或压缩包打开\r\n"
            L"  ・使用 ← → 键或鼠标滚轮翻页\r\n"
            L"  ・按 Home / End 跳转到第一页或最后一页\r\n"
            L"  ・「{settings.clickzones}」默认开启（用查看器工具栏的光标按钮切换）。图片分为 13 个区域，每个区域有各自的操作\r\n"
            L"  ・打开「{settings.tab.click}」选项卡中的「{settings.zonemore}」后，上下两行各分为 7 个，左右两列各分为上・中・下 3 个，四周共 20 个区域（新增区域初始为「{settings.zone.none}」）。新增区域保持「{settings.zone.none}」时，该部分归入相邻的中间按钮\r\n"
            L"  ・在「{settings.tab.click}」选项卡的「操作区域的大小」中，可以一起缩小左右和上下的操作区域（5〜25%，19 为默认，旁边的图显示大小）\r\n"
            L"  ・默认：左右翻页（左为下一页），左上角/右上角跳到最后一页/第一页，上下中间切换上一个/下一个压缩包・文件夹，上方内侧为「{kb.image_only}」和返回上级文件夹，下方一行为书架・历史・缩略图列表・★\r\n"
            L"  ・开启「{settings.reversepage}」后，翻页和第一页/最后一页的左右相反\r\n"
            L"  ・可在设置的「{settings.tab.click}」选项卡中更改中间以外每个区域的操作（双击中间切换全屏）\r\n"
            L"  ・帮助中的按键为默认值，可在设置的「{settings.tab.shortcuts}」中更改\r\n"
            L"\r\n"
            L"■ 打开压缩包\r\n"
            L"  ・支持 ZIP、7z、RAR、TAR（含 tar.gz 等）、CBZ、CBR、CB7、CBT、LZH 压缩包\r\n"
            L"  ・PDF 和图片 EPUB 也可以像压缩包一样作为一本书打开\r\n"
            L"  ・打开压缩包时，按 ↑ ↓ 键切换到同一文件夹中的前后压缩包\r\n"
            L"  ・全屏查看文件夹时，按 ↑ ↓ 键切换到前后文件夹\r\n"
            L"\r\n"
            L"■ 播放视频和音频\r\n"
            L"  ・按 Space 键切换播放/暂停\r\n"
            L"  ・按播放栏的「A」按钮切换自动播放开/关\r\n"
            L"  ・播放栏的重复按钮每按一次，依次切换为「关」「单个文件重复」「继续播放同一文件夹或压缩包中的下一个视频或音频」。「{settings.wrap}」开启时，播完最后一个会回到第一个\r\n"
            L"\r\n"
            L"■ 书库缩略图\r\n"
            L"  ・打开书库后，右侧会先以缩略图列出其中的图片。点击即可显示该页\r\n"
            L"  ・查看页面时按「{kb.nav_up}」（Alt+↑）可回到缩略图列表\r\n"
            L"  ・按住滚轮上下滚动，或使用 Ctrl+滚轮，可改变缩略图大小\r\n"
            L"  ・查看器工具栏的按钮可切换「{settings.archivelist}」\r\n"
            L"\r\n"
            L"■ 鼠标手势\r\n"
            L"  ・在查看器和右侧缩略图列表上，按住右键移动后松开即可操作\r\n"
            L"  ・← {kb.nav_back}　→ {kb.nav_forward}　↑ {kb.prev_archive}　↓ {kb.next_archive}　↑↓ {kb.nav_up}　↓← {kb.last_page}　↓→ {kb.first_page}\r\n"
            L"  ・绘制途中按 Esc 或左键可取消\r\n"
            L"  ・在设置的「{settings.tab.gesture}」选项卡中可更改手势，或改为也能用左键绘制\r\n"},
        {L"help.text.view",
            L"■ 双页显示\r\n"
            L"  ・自动模式下，纵向图片以双页显示，横向图片单独显示\r\n"
            L"  ・按 1 切换单页，按 2 切换双页，按 3 切换自动\r\n"
            L"  ・{kb.binding}（B）：切换{kb.bind_ltr}和{kb.bind_rtl}\r\n"
            L"\r\n"
            L"■ 缩放\r\n"
            L"  ・按住 Ctrl 滚动鼠标滚轮可平滑缩放\r\n"
            L"  ・按下滚轮的同时滚动，也可以平滑缩放\r\n"
            L"  ・按 Ctrl+0 将缩放恢复为 100%。要按实际大小查看，请使用「{kb.original}」\r\n"
            L"  ・缩放比例右侧的锁形按钮可切换「{settings.keepzoom}」（右键单击缩放比例也一样）\r\n"
            L"\r\n"
            L"■ 旋转\r\n"
            L"  ・使用工具栏的旋转按钮或 Ctrl+R 旋转图片\r\n"
            L"  ・在同一本书或文件夹内翻页时会保持旋转（可在设置的「{settings.keeprotation}」中关闭）。双页显示时无法旋转\r\n"
            L"\r\n"
            L"■ 全屏显示\r\n"
            L"  ・按 F11 切换全屏\r\n"
            L"  ・按 Esc 返回正常视图\r\n"
            L"  ・{menu.simple_mode}（X）：隐藏各栏，仅保留侧边栏\r\n"
            L"  ・导航栏右侧形似下方带分隔的窗口的按钮，可以只隐藏文件列表，让文件夹树延伸到底部。再按一次即可恢复。隐藏时仍可照常翻页\r\n"
            L"  ・旁边形似上方带分隔的窗口的按钮，可以只隐藏查看器工具栏。再按一次即可恢复\r\n"
            L"  ・双击也可切换全屏（分配了操作的区域会执行该操作；默认仅中间可切换全屏）\r\n"
            L"\r\n"
            L"■ 栏的显示\r\n"
            L"  ・在设置的「{settings.display}」中可隐藏地址栏和状态栏\r\n"
            L"  ・地址栏（可输入路径跳转）一开始是隐藏的。要显示，请打开「{settings.showaddress}」\r\n"
            L"  ・在同一处开启「{settings.autohidetoolbar}」后，仅当光标移到右侧画面最上方时显示工具栏，图片会占满整个右侧画面\r\n"
            L"\r\n"
            L"■ 页面进度条\r\n"
            L"  ・光标移到查看器底部时显示进度条。点击或拖动可跳到该页，并显示该页的小图和页码\r\n"
            L"  ・可在设置的「{settings.display}」中通过「{settings.pagegauge}」关闭\r\n"
            L"  ・开启「{settings.pagegaugealways}」后，查看器底部会始终显示一条细进度条和页码。图像会显示在其上方，不会重叠。播放视频或只有一张图像时不显示\r\n"
            L"\r\n"
            L"■ 隐藏光标\r\n"
            L"  ・鼠标在图像上 3 秒不动时，光标和光标处的操作提示会消失。移动鼠标即可恢复。隐藏期间仍可点击和使用滚轮\r\n"
            L"  ・可在设置的「{settings.display}」中通过「{settings.hidecursor}」关闭\r\n"
            L"\r\n"
            L"■ 触摸操作\r\n"
            L"  ・双指捏合缩放，横向滑动切换上一页/下一页，放大时拖动可移动图片\r\n"
            L"\r\n"
            L"■ 自动翻页\r\n"
            L"  ・用查看器工具栏的播放按钮或 A 键开始・停止。右键点击按钮可选择间隔（1〜60 秒）\r\n"
            L"  ・在菜单中打开「随机播放」，每次从当前文件夹或压缩包中随机选择显示（可能连续出现同一张，不会停止）。手动翻页时仍按正常顺序\r\n"
            L"  ・手动翻页后仍继续，等待时间重新计算。到达最后时遵循「{settings.wrap}」（关闭时停止）\r\n"
            L"  ・在视频・音频页面和显示缩略图列表时会等待，不翻页\r\n"
            L"\r\n"
            L"■ {corr.title}\r\n"
            L"  ・按 E 键，或在设置的「{settings.display}」中点击「{corr.title}」的「{settings.correction.open}」即可打开窗口。打开时也能翻页，更改会立即显示。不会改动原文件\r\n"
            L"  ・在「{corr.preset}」中选择接近的一项，再用滑块调整。右键点击滑块可将该项恢复为初始值。用「{corr.save}」可保留自己的设置\r\n"
            L"  ・按 Shift+E 开启或关闭。勾选「{corr.own}」后，该书的数值会单独保存\r\n"
            L"  ・工具栏按钮起初是隐藏的（可通过编辑工具栏显示）。对视频和缩略图无效\r\n"
            L"\r\n"
            L"■ {settings.aiupscale}\r\n"
            L"  ・使用的 AI 是“waifu2x”。它学习了大量插画，会把图片重绘为长宽各 2 倍，让模糊的线条和文字变清晰，并去除 JPEG 噪点。适合漫画和插画，照片的细微质感可能会消失\r\n"
            L"  ・仅对以大于原始尺寸显示的图片有效。小图片请开启“{settings.enlarge}”或放大显示。比屏幕大的图片是缩小显示的，因此不会变化\r\n"
            L"  ・先显示普通图片，处理完成后再替换。在本机 GPU 上处理，不会发送到互联网。需要支持 Vulkan 的 GPU。不会改动原文件\r\n"
            L"  ・对 PDF、视频、动态图片、含透明部分的图片以及超过约 420 万像素的图片无效。在设置的「{settings.tab.shortcuts}」中分配按键，即可对比开和关的效果\r\n"
            L"\r\n"
            L"■ 分离/放回查看器\r\n"
            L"  ・用查看器工具栏最右侧的按钮，可将查看器分离到单独的窗口。关闭该窗口即可放回。在分离的窗口中，只有将光标移到最上方时才显示工具栏。在设置的「{settings.display}」中开启「{settings.detachedtoolbar}」后会始终显示（视频和全屏时除外）\r\n"},
        {L"help.text.tree",
            L"■ 四种模式\r\n"
            L"  ・普通模式: 显示收藏夹、常用文件夹和驱动器\r\n"
            L"  ・书架模式: 仅显示您注册的压缩包和文件夹\r\n"
            L"    可以创建书架进行整理\r\n"
            L"  ・历史模式: 按时间倒序显示以前打开过的压缩包、视频和音频\r\n"
            L"  ・★模式：按星级列出已评分的项目\r\n"
            L"  ・简洁模式下，可用树上方的小按钮切换、打开设置，也可以显示查看器工具栏\r\n"
            L"  ・简洁模式下隐藏侧边栏时，也可隐藏上方的小按钮行（设置）。将光标移到窗口最上方即可显示\r\n"
            L"  ・⤒ {ui.treetop}　○ {ui.treereveal}　⤓ {ui.treebottom}\r\n"
            L"\r\n"
            L"■ 收藏夹\r\n"
            L"  ・右键点击文件夹或压缩包，选择「{ctx.addfav}」\r\n"
            L"  ・要取消，请右键选择「{ctx.removefav}」（文件不会被删除）\r\n"
            L"\r\n"
            L"■ 书架\r\n"
            L"  ・右键选择「{ctx.addshelf}」，将项目添加到所选书架\r\n"
            L"  ・右键点击文件夹，选择「{ctx.shelfascat}」，\r\n"
            L"    可一次性添加其中的文件夹、压缩包和图片\r\n"
            L"  ・这样创建的书架会跟随原文件夹：内容变化后，下次显示书架时会自动更新\r\n"
            L"\r\n"
            L"■ 5 级星级评分\r\n"
            L"  ・将光标移到查看器工具栏的五颗星上并点击，即可为正在查看的书籍或图像评 ★1〜5。再次点击相同的星数即可清除（Ctrl+1〜5、右键→「{ctx.rate}」也可以）\r\n"
            L"  ・点击导航栏上的★按钮会显示★画面，与书架形式相同，按星级分层排列。点击其中的项目即可在原位置打开。压缩包和 PDF 以整个压缩包为单位\r\n"
            L"  ・可在设置的「{settings.display}」中通过「{settings.starrating}」关闭。关闭后评分仍会保留\r\n"
            L"\r\n"
            L"■ NAS 和其他电脑（网络）\r\n"
            L"  ・展开树中驱动器下方的「{tree.network}」，即可列出同一网络中的 NAS 和电脑（全部找到可能需要约 30 秒）\r\n"
            L"  ・如果没有列出，请点击「{net.add}」，输入 NAS 的名称或 IP 地址。要移除，请右键选择「{net.remove}」\r\n"
            L"  ・需要密码时会显示 Windows 的输入窗口。密码不会保存在 karikari 的设置中\r\n"
            L"  ・显示「{net.offline}」时，折叠后重新展开即可再次连接\r\n"
            L"\r\n"
            L"■ 筛选树\r\n"
            L"  ・在标题行的输入框中输入文字，只保留名称中包含该文字的项目\r\n"
            L"  ・普通模式: 在已展开的文件夹中查找（不查找未展开的文件夹）\r\n"
            L"  ・书架模式: 在所有书架及其中的书中查找\r\n"
            L"  ・匹配的项目以粗体显示。清空输入框即可恢复\r\n"
            L"  ・切换模式时，输入框会被清空\r\n"},
        {L"help.text.file",
            L"■ 文件列表显示\r\n"
            L"  ・使用顶部按钮在列表视图和网格（缩略图）视图之间切换\r\n"
            L"  ・在网格视图上按 Ctrl+滚轮，或按住滚轮并滚动，可更改缩略图大小\r\n"
            L"  ・{nav.hover}（P）：鼠标停在图片或压缩包上时显示预览\r\n"
            L"\r\n"
            L"■ 重命名\r\n"
            L"  ・选择文件或文件夹后按 F2 即可就地编辑名称\r\n"
            L"\r\n"
            L"■ 删除文件\r\n"
            L"  ・按 Delete 键或使用右键菜单删除\r\n"
            L"  ・删除的文件会移至回收站。在无法使用回收站的位置（如网络驱动器），\r\n"
            L"    会先确认是否永久删除\r\n"
            L"\r\n"
            L"■ 筛选文件\r\n"
            L"  ・在文件列表上方的输入框中输入文字，\r\n"
            L"    只显示名称匹配的文件\r\n"
            L"\r\n"
            L"■ 搜索子文件夹（深度筛选）\r\n"
            L"  ・按树筛选框右侧的放大镜按钮（Ctrl+Shift+F），筛选框会进行深度搜索。再按一次恢复\r\n"
            L"  ・在框中输入名称的一部分并按 Enter，会遍历树中所选文件夹下的所有文件夹（不搜索压缩包内部）\r\n"
            L"  ・树只显示到该文件夹的路径，以及名称匹配的文件夹・压缩包・图片・视频，匹配项为粗体\r\n"
            L"  ・点击一行即可像普通树一样打开（图片会打开其文件夹并显示该图片）\r\n"
            L"  ・右键点击文件夹并选择「在此文件夹中搜索…」，也可从该文件夹搜索\r\n"
            L"  ・用空格分隔的词须全部包含。按 Esc 停止，清空输入框则恢复原来的树\r\n"},
        {L"help.text.settings",
            L"  ・语言和主题（{settings.theme.light} / {settings.theme.dark}）选择后立即切换，\r\n"
            L"    按「{settings.ok}」后保存\r\n"
            L"  ・其他设置在按「{settings.ok}」后生效\r\n"
            L"\r\n"
            L"■ 更改键盘快捷键\r\n"
            L"  ・在设置画面的「{settings.tab.shortcuts}」标签页中可自定义所有操作的按键\r\n"
            L"  ・可以为一个操作分配多个按键\r\n"
            L"  ・也可分配鼠标按键、滚轮、F13-F24 和媒体键\r\n"
            L"\r\n"
            L"■ 更改鼠标手势\r\n"
            L"  ・在「{settings.tab.gesture}」选项卡中可添加、修改、删除手势。可直接绘制或用箭头按钮输入\r\n"
            L"  ・还可选择使用的按键（右键/左键）、是否显示轨迹及其颜色\r\n"
            L"  ・右侧（查看器和列表）的右键菜单默认不显示，可在此选项卡中开启\r\n"
            L"\r\n"
            L"■ 选择和重新排列工具栏按钮\r\n"
            L"  ・在「{settings.display}」选项卡的「{settings.toolbarbuttons}」中点击「{toolbar.edit}」，会保存并关闭设置，然后开始编辑\r\n"
            L"  ・拖动按钮即可移动。右键点击工具栏可选择显示或隐藏（「{toolbar.reset}」也在这里）\r\n"
            L"  ・完成后请点击「{toolbar.done}」或按 Esc 键\r\n"},
    };
}

static void LoadZhTW()
{
    g_strings = {
        {L"tree.desktop",    L"桌面"},
        {L"tree.downloads",  L"下載"},
        {L"tree.documents",  L"文件"},
        {L"tree.pictures",   L"圖片"},
        {L"tree.videos",     L"影片"},
        {L"tree.music",      L"音樂"},
        {L"tree.localdisk",  L"本機磁碟"},
        {L"tree.network", L"網路"},
        {L"net.searching", L"正在搜尋…"},
        {L"net.none", L"找不到"},
        {L"net.add", L"新增 NAS 或共用資料夾…"},
        {L"net.rescan", L"重新搜尋"},
        {L"net.remove", L"從清單移除"},
        {L"net.addtitle", L"新增 NAS 或共用資料夾"},
        {L"net.prompt", L"NAS 名稱或 IP 位址（例如 192.168.1.10）"},
        {L"net.badname", L"無法使用此名稱"},
        {L"net.offline", L"無法連線"},
        {L"net.denied", L"無法存取"},
        {L"list.name",       L"名稱"},
        {L"list.size",       L"大小"},
        {L"list.type",       L"類型"},
        {L"list.date",       L"修改日期"},
        {L"list.filter",     L"篩選"},
        {L"type.folder",     L"資料夾"},
        {L"type.file",       L"檔案"},
        {L"type.jpeg",       L"JPEG 圖片"},
        {L"type.png",        L"PNG 圖片"},
        {L"type.svg",        L"SVG 圖片"},
        {L"type.psd",        L"PSD 圖片"},
        {L"type.gif",        L"GIF 圖片"},
        {L"type.bmp",        L"BMP 圖片"},
        {L"type.webp",       L"WebP 圖片"},
        {L"type.avif",       L"AVIF 圖片"},
        {L"type.tiff",       L"TIFF 圖片"},
        {L"type.ico",        L"圖示"},
        {L"type.zip",        L"ZIP 壓縮檔"},
        {L"type.7z",         L"7z 壓縮檔"},
        {L"type.rar",        L"RAR 壓縮檔"},
        {L"type.lzh",        L"LZH 壓縮檔"},
        {L"type.pdf",        L"PDF 文件"},
        {L"type.epub",       L"EPUB 電子書"},
        {L"ctx.fullscreen",      L"全螢幕"},
        {L"ctx.copyimage",       L"複製圖片"},
        {L"ctx.copypath",        L"複製路徑"},
        {L"ctx.copyparentpath",  L"複製上層資料夾路徑"},
        {L"ctx.openassoc",       L"用預設程式開啟"},
        {L"ctx.explorer",        L"在檔案總管中顯示"},
        {L"ctx.addfav",          L"加入我的最愛"},
        {L"ctx.removefav",       L"從我的最愛移除"},
        {L"ctx.removehistory",   L"從歷史記錄中刪除"},
        {L"ui.stars",          L"星號"},
        {L"settings.toolbarbuttons", L"變更畫面上方的按鈕"},
        {L"toolbar.edit", L"變更..."},
        {L"corr.title", L"影像校正"},
        {L"corr.on", L"啟用校正"},
        {L"corr.own", L"僅對本書使用個別設定"},
        {L"corr.preset", L"預設組合"},
        {L"corr.preset.custom", L"（手動調整）"},
        {L"corr.preset.none", L"不校正"},
        {L"corr.preset.line", L"讓淺線條更清晰"},
        {L"corr.preset.yellow", L"泛黃的書"},
        {L"corr.preset.dark", L"偏暗的掃描"},
        {L"corr.preset.night", L"夜間閱讀"},
        {L"corr.save", L"儲存..."},
        {L"corr.savename", L"預設組合名稱"},
        {L"corr.delete", L"刪除"},
        {L"corr.tab.basic", L"基本"},
        {L"corr.tab.color", L"色彩"},
        {L"corr.tab.tone", L"明暗"},
        {L"corr.tab.edge", L"輪廓"},
        {L"corr.auto", L"自動校正"},
        {L"corr.brightness", L"亮度"},
        {L"corr.contrast", L"對比"},
        {L"corr.sharpen", L"銳利化"},
        {L"corr.gray", L"轉為黑白"},
        {L"corr.tone", L"色彩"},
        {L"corr.tone.color", L"原樣"},
        {L"corr.tone.gray", L"黑白"},
        {L"corr.tone.sepia", L"復古棕"},
        {L"corr.paper", L"去除泛黃"},
        {L"corr.temperature", L"色溫"},
        {L"corr.saturation", L"飽和度"},
        {L"corr.invert", L"反轉明暗"},
        {L"corr.gamma", L"伽瑪"},
        {L"corr.inblack", L"輸入黑點"},
        {L"corr.inwhite", L"輸入白點"},
        {L"corr.outblack", L"輸出黑點"},
        {L"corr.outwhite", L"輸出白點"},
        {L"corr.curve", L"色調曲線"},
        {L"corr.ch.all", L"全部"},
        {L"corr.ch.red", L"紅"},
        {L"corr.ch.green", L"綠"},
        {L"corr.ch.blue", L"藍"},
        {L"corr.curvereset", L"重設曲線"},
        {L"corr.curvenote", L"按一下線條可新增點，拖曳可移動，按右鍵可刪除。灰色圖形是目前頁面的亮度分布"},
        {L"corr.radius", L"半徑"},
        {L"corr.threshold", L"臨界值"},
        {L"corr.blur", L"模糊"},
        {L"corr.compare", L"按住查看原圖"},
        {L"corr.reset", L"還原"},
        {L"corr.close", L"關閉"},
        {L"settings.correction.open", L"開啟..."},
        {L"kb.correction", L"影像校正視窗"},
        {L"kb.correction_toggle", L"影像校正開/關"},
        {L"settings.toolbarbuttons.note", L"可以隱藏不用的按鈕，或調整順序。按下後本設定視窗會關閉（已變更的設定會儲存），畫面上會顯示操作方法"},
        {L"settings.correction.note", L"讓淺淡的線條、泛黃的頁面和偏暗的掃描檔更易看清。不會更動原檔案"},
        {L"toolbar.help.title", L"正在編輯工具列按鈕"},
        {L"toolbar.help", L"・移動：按住左鍵拖曳按鈕（可移到左右任一側）\n・隱藏 / 顯示：在工具列上按右鍵，切換勾選\n・恢復原狀：右鍵選單中的「還原預設按鈕」\n\n完成後，請按下方按鈕或 Esc 鍵"},
        {L"toolbar.done", L"結束編輯"},
        {L"toolbar.zoomnumber", L"縮放比例數字"},
        {L"toolbar.pagenumber", L"頁碼顯示"},
        {L"toolbar.reset", L"還原預設按鈕"},
        {L"toolbar.arrangetip", L"拖曳以重新排列，按右鍵選擇顯示或隱藏（按 Esc 結束）"},
        {L"viewer.detach",     L"將檢視器分離到獨立的視窗"},
        {L"viewer.attach",     L"將檢視器放回主視窗"},
        {L"ctx.removestar",    L"取消星號"},
        {L"stars.unrated", L"未評分"},
        {L"ctx.rate", L"評分"},
        {L"ctx.rateclear", L"清除評分"},
        {L"status.ratingRemoved", L"已清除評分"},
        {L"stars.empty",       L"還沒有項目（可用檢視器上方的星星評分）"},
        {L"history.empty",     L"還沒有歷史記錄"},
        {L"dlg.starsclear",    L"確定取消所有星號嗎？"},
        {L"ctx.removemissingstars", L"取消找不到的星號（%d 個）"},
        {L"dlg.removemissingstars", L"確定取消 %d 個找不到檔案的星號嗎？"},
        {L"shelf.empty",         L"此書架還沒有書"},
        {L"shelf.books",         L"%d本"},
        {L"folder.empty",        L"此資料夾是空的"},
        {L"shelf.none",          L"還沒有書架"},
        {L"ctx.rename",          L"重新命名"},
        {L"ctx.delete",          L"刪除"},
        {L"ctx.properties",      L"內容"},
        {L"open.media", L"圖片、壓縮檔、影片和音訊"},
        {L"open.all", L"所有檔案"},
        {L"dlg.confirm",    L"確認"},
        {L"dlg.delete",     L"確定刪除「%s」嗎？"},
        {L"dlg.settings",   L"設定"},
        {L"status.cantplay",     L"無法播放（請放置 libmpv-2.dll）"},
        {L"status.cantopen",     L"無法開啟壓縮檔（找不到 7z.dll 或格式不支援）"},
        {L"notice.extract",      L"請先完整解壓縮 zip 檔案，然後再執行。\n\n若直接從 zip 中執行，將無法載入所需檔案，無法開啟壓縮檔與影片，設定也不會保留。"},
        {L"notice.missing",      L"無法載入所需檔案，無法開啟壓縮檔。\n請將其放在與 karikari.exe 相同的資料夾中。"},
        {L"status.loading",      L"載入中..."},
        {L"status.loadfailed", L"無法載入圖片（已損毀或格式不支援）"},
        {L"status.encrypted", L"不支援有密碼的壓縮檔"},
        {L"status.nofiles", L"沒有可顯示的檔案"},
        {L"status.notfound", L"找不到檔案"},
        {L"viewer.zone.prevpage", L"上一頁"},
        {L"viewer.zone.nextpage", L"下一頁"},
        {L"viewer.zone.prevbook", L"上一個壓縮檔"},
        {L"viewer.zone.nextbook", L"下一個壓縮檔"},
        {L"viewer.zone.prevfolder", L"上一個資料夾"},
        {L"viewer.zone.nextfolder", L"下一個資料夾"},
        {L"status.nospace", L"磁碟空間不足，無法開啟內部壓縮檔"},
        {L"nav.history",    L"歷史"},
        {L"nav.favorites",  L"我的最愛"},
        {L"ui.folder",      L"資料夾"},
        {L"ui.treetop",     L"捲動到頂端"},
        {L"ui.treebottom",  L"捲動到底端"},
        {L"ui.treereveal",  L"顯示目前位置"},
        {L"ui.address",     L" 地址(A)"},
        {L"ui.bookshelf",   L"書架"},
        {L"ui.history",     L"歷史"},
        {L"ui.settings",    L"設定"},
        {L"ui.help",        L"說明"},
        {L"nav.back",       L"返回"},
        {L"nav.forward",    L"前進"},
        {L"nav.up",         L"上層"},
        {L"nav.simple_viewertb", L"顯示檢視器工具列（簡潔模式）"},
        {L"nav.refresh",    L"重新整理"},
        {L"nav.list",       L"清單檢視"},
        {L"nav.grid",       L"格狀檢視"},
        {L"nav.hover",      L"懸停預覽"},
        {L"nav.toggle_bars", L"隱藏各列"},
        {L"nav.toggle_sidebar", L"隱藏側邊欄"},
        {L"nav.toggle_viewertb", L"隱藏檢視器工具列"},
        {L"nav.toggle_navbar", L"隱藏導覽列"},
        {L"nav.toggle_addressbar", L"切換網址列"},
        {L"menu.open",        L"開啟..."},
        {L"menu.open_folder", L"開啟資料夾..."},
        {L"menu.simple_mode", L"簡潔模式"},
        {L"kb.fit_window",  L"符合視窗"},
        {L"kb.fit_width",   L"符合寬度"},
        {L"kb.fit_height",  L"符合高度"},
        {L"kb.original",    L"原始大小"},
        {L"kb.zoom_in",     L"放大"},
        {L"kb.zoom_out",    L"縮小"},
        {L"kb.view_auto",   L"自動"},
        {L"kb.view_single", L"單頁"},
        {L"kb.view_spread", L"雙頁"},
        {L"kb.binding",     L"裝訂方向"},
        {L"kb.rotate",      L"順時針旋轉"},
        {L"kb.prev_page",      L"上一頁"},
        {L"kb.next_page",      L"下一頁"},
        {L"kb.first_page",     L"第一頁"},
        {L"kb.last_page",      L"最後一頁"},
        {L"kb.prev_archive",   L"上一書庫"},
        {L"kb.next_archive",   L"下一書庫"},
        {L"kb.nav_back",       L"後退"},
        {L"kb.nav_forward",    L"前進"},
        {L"kb.nav_up",         L"上層資料夾"},
        {L"kb.open_item",      L"開啟/展開"},
        {L"kb.fullscreen",     L"全螢幕切換"},
        {L"kb.zoom_reset",     L"重設縮放"},
        {L"kb.copy_image",     L"複製影像"},
        {L"kb.rotate_ccw",     L"逆時針旋轉"},
        {L"kb.rename",         L"重新命名"},
        {L"kb.delete_file",    L"刪除檔案"},
        {L"kb.play_pause",     L"播放/暫停"},
        {L"kb.refresh",        L"重新整理"},
        {L"kb.help",           L"說明"},
        {L"kb.escape",         L"退出全螢幕"},
        {L"kb.bookshelf",      L"切換書架"},
        {L"kb.history",        L"切換歷史"},
        {L"kb.stars",         L"切換星號"},
        {L"kb.keep_zoom",     L"保持縮放"},
        {L"kb.simple_viewer_toolbar", L"顯示檢視器工具列（簡潔模式）"},
        {L"kb.list_view",      L"清單檢視"},
        {L"kb.grid_view",      L"格線檢視"},
        {L"kb.hover_preview",  L"懸停預覽"},
        {L"kb.settings",       L"設定"},
        {L"kb.view_cycle",     L"切換檢視模式"},
        {L"kb.image_only",    L"僅顯示圖片（簡潔模式＋隱藏側邊欄）"},
        {L"kb.page_list",     L"縮圖列表"},
        {L"kb.search",     L"深度篩選"},
        {L"ui.search",     L"深度篩選（搜尋子資料夾）"},
        {L"search.cue",     L"在「%s」下深度搜尋…"},
        {L"search.running",     L"搜尋中…"},
        {L"search.count",     L"%d 個"},
        {L"search.limit",     L"%d 個（上限）"},
        {L"ctx.searchhere",     L"在此資料夾中搜尋…"},
        {L"kb.slideshow",     L"自動翻頁"},
        {L"kb.detach_viewer",  L"分離/放回檢視器"},
        {L"kb.rate_1", L"評 1 星/取消"},
        {L"kb.rate_2", L"評 2 星/取消"},
        {L"kb.rate_3", L"評 3 星/取消"},
        {L"kb.rate_4", L"評 4 星/取消"},
        {L"kb.rate_5", L"評 5 星/取消"},
        {L"kb.slideshow_shuffle",     L"自動翻頁隨機播放"},
        {L"slideshow.shuffle",     L"隨機播放"},
        {L"slideshow.interval",     L"自動翻頁間隔"},
        {L"slideshow.seconds",     L"%d 秒"},
        {L"slideshow.second1",     L"%d 秒"},
        {L"slideshow.tip",     L"右鍵可選擇間隔"},
        {L"kb.bind_ltr",       L"左裝訂"},
        {L"kb.bind_rtl",       L"右裝訂"},
        {L"ctx.addshelf",       L"加入書架"},
        {L"ctx.removeshelf",    L"從書架移除"},
        {L"ctx.newshelf",       L"建立新書架..."},
        {L"ctx.shelfascat",     L"將資料夾加入為書架"},
        {L"ctx.shelfname",      L"建立新書架"},
        {L"ctx.shelfprompt",    L"請輸入書架名稱:"},
        {L"ctx.deleteshelf",    L"刪除此書架"},
        {L"sort.asc",           L"升冪"},
        {L"sort.desc",          L"降冪"},
        {L"ui.clearall",        L"全部刪除"},
        {L"ui.renamethis",      L"重新命名"},
        {L"ui.filter",          L"篩選..."},
        {L"edit.undo", L"復原"},
        {L"edit.cut", L"剪下"},
        {L"edit.copy", L"複製"},
        {L"edit.paste", L"貼上"},
        {L"edit.delete", L"刪除"},
        {L"edit.selectall", L"全選"},
        {L"drive.network",      L"網路磁碟機"},
        {L"drive.removable",    L"卸除式磁碟"},
        {L"drive.cdrom",        L"CD/DVD 光碟機"},
        {L"drive.local",        L"本機磁碟"},
        {L"media.repeat.off",   L"重複：關"},
        {L"media.repeat.one",   L"重複：單一檔案"},
        {L"media.repeat.next",  L"重複：繼續播放下一個影片或音訊"},
        {L"media.autoplay",     L"自動播放"},
        {L"media.speed",        L"播放速度"},
        {L"media.volume",       L"音量"},
        {L"dlg.bookshelfclear", L"確定刪除所有書架記錄嗎？"},
        {L"dlg.shelfdelete", L"要刪除這個書架嗎？（檔案本身不會被刪除）"},
        {L"dlg.historyclear",   L"確定清除所有歷史記錄嗎？"},
        {L"group.today",        L"今天"},
        {L"group.yesterday",    L"昨天"},
        {L"group.thisweek",     L"本週"},
        {L"group.lastweek",     L"上週"},
        {L"group.older",        L"更早"},
        // 設定對話框
        {L"settings.tab.general",   L"一般"},
        {L"settings.tab.shortcuts", L"快捷鍵"},
        {L"settings.nav",           L"導覽"},
        {L"settings.wrap",          L"循環到開頭"},
        {L"settings.spreadfirst",   L"雙頁首頁單獨顯示"},
        {L"settings.spreadfirst.note", L"跨頁顯示時，只有第 1 頁（封面）單獨顯示"},
        {L"settings.reversepage",   L"翻頁按鈕和螢幕點擊的左右以右側為下一頁"},
        {L"settings.clickzones",    L"透過點擊圖片進行操作"},
        {L"settings.zonemore", L"增加區域（四周 20 個）"},
        {L"settings.gesture",      L"使用滑鼠手勢"},
        {L"settings.gesturetrail", L"顯示手勢軌跡"},
        {L"settings.gesturecolor", L"軌跡顏色"},
        {L"settings.gesturecolor.orange", L"橘色"},
        {L"settings.gesturecolor.green", L"綠色"},
        {L"settings.gesturecolor.cyan", L"青色"},
        {L"settings.gesturecolor.red", L"紅色"},
        {L"settings.gesturecolor.yellow", L"黃色"},
        {L"settings.gesturecolor.system", L"Windows 強調色"},
        {L"settings.viewermenu", L"在右側（檢視器和清單）顯示右鍵選單"},
        {L"settings.gesturebutton", L"手勢按鍵"},
        {L"settings.gesturebutton.right", L"右鍵"},
        {L"settings.gesturebutton.left", L"左鍵（僅檢視器）"},
        {L"settings.gesturebutton.both", L"右鍵和左鍵（左鍵僅檢視器）"},
        {L"settings.tab.gesture", L"滑鼠手勢"},
        {L"settings.tab.click", L"螢幕點擊操作"},
        {L"settings.zone.none", L"無"},
        {L"settings.zone.help", L"圖片分為若干區域，可為中間以外的每個區域分別選擇左鍵點擊的操作。中間區域按兩下切換全螢幕，拖曳可移動圖片。"},
        {L"settings.zone.edge", L"操作區域的大小（%）。數值越小，左右和上下的操作區域越窄，中間不做任何操作的區域越大"},
        {L"settings.zone.prevbook", L"上一個壓縮檔・資料夾"},
        {L"settings.zone.nextbook", L"下一個壓縮檔・資料夾"},
        {L"settings.gesture.add", L"新增"},
        {L"settings.gesture.edit", L"修改"},
        {L"settings.gesture.remove", L"刪除"},
        {L"settings.gesture.reset", L"還原預設手勢"},
        {L"settings.gesture.draw", L"在此按住滑鼠按鍵拖曳來繪製"},
        {L"settings.gesture.clear", L"清除"},
        {L"settings.gesture.title", L"編輯手勢"},
        {L"settings.gesture.limit", L"最多 4 筆。不能連續兩次畫同一方向"},
        {L"settings.fileload",      L"檔案載入"},
        {L"settings.recursive",     L"顯示子資料夾圖片"},
        {L"settings.recursive.note", L"開啟資料夾時，其中子資料夾裡的圖片也一起列出"},
        {L"settings.media",         L"媒體"},
        {L"settings.autoplay",      L"自動播放"},
        {L"settings.perf",          L"效能"},
        {L"settings.memsection",    L"記憶體"},
        {L"settings.cache",         L"快取上限"},
        {L"settings.cache.note", L"保存預讀圖片的記憶體上限。越大，返回之前的頁面時顯示越快"},
        {L"settings.thumbdisksection", L"縮圖儲存"},
        {L"settings.thumbdisk",     L"將壓縮檔與資料夾封面儲存到磁碟（下次顯示更快）"},
        {L"settings.thumbdiskmb",   L"上限 (MB)"},
        {L"settings.thumbdiskused", L"已用：%s"},
        {L"settings.thumbdiskclear",L"刪除已儲存的縮圖"},
        {L"settings.thumbdisknote",  L"超出上限時，會自動從最久未使用的開始刪除。"},
        {L"settings.thumbdiskclearconfirm", L"要刪除所有已儲存的縮圖（%s）嗎？\n\n原始圖片和壓縮檔不會被刪除。\n下次顯示時會重新產生縮圖（屆時會稍慢一些）。"},
        {L"settings.display",       L"顯示"},
        {L"settings.uisection", L"介面顯示"},
        {L"settings.enlarge",       L"「符合視窗」時也放大小圖片"},
        {L"settings.archivelist",   L"開啟壓縮檔時顯示縮圖清單"},
        {L"settings.keepzoom",      L"翻頁時保持縮放（下一頁從閱讀起點顯示）"},
        {L"settings.keeprotation",  L"在同一本書或資料夾內保持圖片旋轉"},
        {L"settings.theme", L"佈景主題"},
        {L"settings.theme.light", L"淺色"},
        {L"settings.theme.dark", L"深色"},
        {L"settings.checkupdate", L"啟動時檢查更新"},
        {L"settings.language", L"語言"},
        {L"settings.updates", L"更新"},
        {L"notice.openfail", L"無法開啟瀏覽器。請開啟以下頁面："},
        {L"notice.copyurl", L"複製網址"},
        {L"settings.threshold",     L"視為直圖的寬高比上限"},
        {L"settings.threshold.note", L"顯示為「自動」時，寬÷高不大於此值的頁面視為直向，並排成跨頁顯示"},
        {L"settings.thumbsize",     L"格狀縮圖大小"},
        {L"settings.thumbsize.note", L"格狀顯示（縮圖清單）中圖片的大小"},
        {L"settings.previewsize",   L"懸停預覽大小"},
        {L"settings.previewsize.note", L"導覽列的預覽開啟時，將游標停在樹狀或清單中的圖片、壓縮檔上所顯示預覽的大小"},
        {L"settings.fontsize",      L"字型大小"},
        {L"settings.fontsize.note", L"樹狀、檔案清單、歷史記錄、狀態列等左側和下方文字的大小"},
        {L"settings.navbarscale",      L"導覽列按鈕大小 (%)"},
        {L"settings.navbarscale.note", L"最上方一列（上一頁、下一頁、書架、設定等）按鈕的大小。50〜100，100 為原始大小"},
        {L"settings.showaddress",   L"顯示網址列"},
        {L"settings.showstatus",    L"顯示狀態列"},
        {L"settings.autohidetoolbar", L"僅在游標移到檢視器工具列上時顯示"},
        {L"settings.detachedtoolbar", L"在分離的視窗中也一律顯示工具列"},
        {L"settings.hidefilelist", L"僅隱藏檔案清單（擴大資料夾樹）"},
        {L"settings.simplehidesidenav", L"簡潔模式下隱藏側邊欄時，也隱藏上方的小按鈕列"},
        {L"settings.simplehidesidenav.note", L"將游標移到視窗最上方時，在圖片上顯示該列"},
        {L"settings.pagegauge",       L"游標移到檢視器底部時顯示頁面進度條"},
        {L"settings.pagegaugealways", L"一律顯示頁面進度條（不遮住圖片）"},
        {L"settings.hidecursor",      L"滑鼠在影像上不動時隱藏游標"},
        {L"settings.aisection", L"AI"},
        {L"settings.aiupscale", L"用 AI 提升放大顯示圖片的畫質"},
        {L"settings.aiupscale.note", L"由適合漫畫與插畫的放大 AI「waifu2x」將圖片重繪為長寬各 2 倍，讓線條與文字更清晰，並去除 JPEG 雜訊。在本機 GPU 上處理，不會向外傳送圖片。不會更動原檔案。僅對以大於原始尺寸顯示的圖片有效"},
        {L"status.ainotavailable", L"此電腦無法使用 AI 畫質增強"},
        {L"settings.starrating", L"使用 5 級星級評分"},
        {L"settings.starrating.note", L"開啟後，按一下工具列上的星星即可為書籍和圖片評 ★1〜5。已評分的項目會依星級排列在★畫面中"},
        {L"settings.action",        L"動作"},
        {L"settings.key",           L"按鍵"},
        {L"settings.addkey",        L"新增操作..."},
        {L"settings.removekey",     L"刪除操作"},
        {L"settings.resetkeys",     L"重設快捷鍵"},
        {L"settings.resetall",      L"重設所有設定"},
        {L"settings.ok",            L"確定"},
        {L"settings.cancel",        L"取消"},
        {L"settings.resetconfirm",  L"恢復所有預設設定？"},
        {L"settings.keycapture",    L"按鍵輸入"},
        {L"settings.keyprompt",     L"請按鍵、滑鼠按鍵或捲動滾輪。\n\n雙擊以及按住 Ctrl / Shift / Alt 的左/右鍵點擊\n請在此視窗內進行。"},
        {L"input.left", L"左鍵點擊"},
        {L"input.right", L"右鍵點擊"},
        {L"input.middle", L"中鍵"},
        {L"input.x1", L"側鍵(返回)"},
        {L"input.x2", L"側鍵(前進)"},
        {L"input.wheel_up", L"滾輪向上"},
        {L"input.wheel_down", L"滾輪向下"},
        {L"input.tilt_left", L"滾輪左傾"},
        {L"input.tilt_right", L"滾輪右傾"},
        {L"input.mid_wheel_up", L"中鍵+滾輪上"},
        {L"input.mid_wheel_down", L"中鍵+滾輪下"},
        {L"input.dblclick", L"雙擊"},
        {L"input.gesture", L"手勢"},
        {L"gesture.none", L"（無）"},
        {L"settings.keyprompt.gesture", L"按住右鍵拖曳即可登記為滑鼠手勢。"},
        {L"kb.zoom_in_smooth", L"平滑放大"},
        {L"kb.zoom_out_smooth", L"平滑縮小"},
        {L"settings.keyconflict", L"此輸入已指派給上述操作。要重新指派嗎？"},
        // 說明對話框
        {L"help.title",         L"說明 - karikari 使用方法"},
        {L"help.tab.basic",     L"基本操作"},
        {L"help.tab.view",      L"顯示模式"},
        {L"help.tab.tree",      L"樹狀檢視"},
        {L"help.tab.file",      L"檔案操作"},
        {L"help.tab.settings",  L"設定"},
        {L"help.tab.about",     L"關於"},
        {L"help.version",       L"版本 1.0.0"},
        {L"help.subtitle",      L"圖片・影片・壓縮檔檢視器"},
        {L"help.authorlabel",   L"作者:"},
        {L"help.authorname",    L"shimao"},
        {L"help.desclabel",     L"說明:"},
        {L"help.desc1",         L"直接瀏覽 ZIP/RAR/7z 壓縮檔。支援跨頁顯示和影片播放。"},
        {L"help.desc2",         L""},
        {L"help.close",         L"關閉"},
        {L"help.checkupdate",    L"檢查更新"},
        {L"help.update.checking", L"檢查中..."},
        {L"help.update.latest",  L"已是最新版本"},
        {L"help.update.available", L"v%s 可用"},
        {L"update.popup", L"有新版本 %s 可用。\n要開啟下載頁面嗎？"},
        {L"help.update.error",   L"無法檢查更新"},
        {L"help.update.download", L"下載"},
        {L"help.text.basic",
            L"■ 檢視圖片\r\n"
            L"  ・從左側的樹狀檢視或檔案清單中選擇資料夾或壓縮檔開啟\r\n"
            L"  ・使用 ← → 鍵或滑鼠滾輪翻頁\r\n"
            L"  ・按 Home / End 跳到第一頁或最後一頁\r\n"
            L"  ・「{settings.clickzones}」預設開啟（用檢視器工具列的游標按鈕切換）。圖片分為 13 個區域，每個區域有各自的操作\r\n"
            L"  ・開啟「{settings.tab.click}」分頁中的「{settings.zonemore}」後，上下兩列各分為 7 個，左右兩欄各分為上・中・下 3 個，四周共 20 個區域（新增區域初始為「{settings.zone.none}」）。新增區域保持「{settings.zone.none}」時，該部分歸入相鄰的中間按鈕\r\n"
            L"  ・在「{settings.tab.click}」分頁的「操作區域的大小」中，可以一起縮小左右和上下的操作區域（5〜25%，19 為預設，旁邊的圖顯示大小）\r\n"
            L"  ・預設：左右翻頁（左為下一頁），左上角/右上角跳到最後一頁/第一頁，上下中間切換上一個/下一個壓縮檔・資料夾，上方內側為「{kb.image_only}」和回到上層資料夾，下方一列為書架・歷史・縮圖清單・★\r\n"
            L"  ・開啟「{settings.reversepage}」後，翻頁和第一頁/最後一頁的左右相反\r\n"
            L"  ・可在設定的「{settings.tab.click}」分頁中變更中間以外每個區域的操作（在中間按兩下切換全螢幕）\r\n"
            L"  ・說明中的按鍵為預設值，可在設定的「{settings.tab.shortcuts}」中變更\r\n"
            L"\r\n"
            L"■ 開啟壓縮檔\r\n"
            L"  ・支援 ZIP、7z、RAR、TAR（含 tar.gz 等）、CBZ、CBR、CB7、CBT、LZH 壓縮檔\r\n"
            L"  ・PDF 和圖片 EPUB 也可以像壓縮檔一樣當作一本書開啟\r\n"
            L"  ・開啟壓縮檔時，按 ↑ ↓ 鍵切換到同一資料夾中的前後壓縮檔\r\n"
            L"  ・全螢幕檢視資料夾時，按 ↑ ↓ 鍵切換到前後資料夾\r\n"
            L"\r\n"
            L"■ 播放影片和音訊\r\n"
            L"  ・按 Space 鍵切換播放/暫停\r\n"
            L"  ・按播放列的「A」按鈕切換自動播放開/關\r\n"
            L"  ・播放列的重複按鈕每按一次，依序切換為「關」「單一檔案重複」「繼續播放同一資料夾或壓縮檔中的下一個影片或音訊」。「{settings.wrap}」開啟時，播完最後一個會回到第一個\r\n"
            L"\r\n"
            L"■ 書庫縮圖\r\n"
            L"  ・開啟書庫後，右側會先以縮圖列出其中的圖片。點選即可顯示該頁\r\n"
            L"  ・檢視頁面時按「{kb.nav_up}」（Alt+↑）可回到縮圖清單\r\n"
            L"  ・按住滾輪上下捲動，或使用 Ctrl+滾輪，可變更縮圖大小\r\n"
            L"  ・檢視器工具列的按鈕可切換「{settings.archivelist}」\r\n"
            L"\r\n"
            L"■ 滑鼠手勢\r\n"
            L"  ・在檢視器和右側縮圖清單上，按住右鍵移動後放開即可操作\r\n"
            L"  ・← {kb.nav_back}　→ {kb.nav_forward}　↑ {kb.prev_archive}　↓ {kb.next_archive}　↑↓ {kb.nav_up}　↓← {kb.last_page}　↓→ {kb.first_page}\r\n"
            L"  ・繪製途中按 Esc 或左鍵可取消\r\n"
            L"  ・在設定的「{settings.tab.gesture}」分頁中可變更手勢，或改為也能用左鍵繪製\r\n"},
        {L"help.text.view",
            L"■ 雙頁顯示\r\n"
            L"  ・自動模式下，直向圖片以雙頁顯示，橫向圖片單獨顯示\r\n"
            L"  ・按 1 切換單頁，按 2 切換雙頁，按 3 切換自動\r\n"
            L"  ・{kb.binding}（B）：切換{kb.bind_ltr}和{kb.bind_rtl}\r\n"
            L"\r\n"
            L"■ 縮放\r\n"
            L"  ・按住 Ctrl 滾動滑鼠滾輪可平滑縮放\r\n"
            L"  ・按下滾輪的同時滾動，也可以平滑縮放\r\n"
            L"  ・按 Ctrl+0 將縮放恢復為 100%。要以實際大小檢視，請使用「{kb.original}」\r\n"
            L"  ・縮放比例右側的鎖形按鈕可切換「{settings.keepzoom}」（右鍵按一下縮放比例也一樣）\r\n"
            L"\r\n"
            L"■ 旋轉\r\n"
            L"  ・使用工具列的旋轉按鈕或 Ctrl+R 旋轉圖片\r\n"
            L"  ・在同一本書或資料夾內翻頁時會保持旋轉（可在設定的「{settings.keeprotation}」中關閉）。雙頁顯示時無法旋轉\r\n"
            L"\r\n"
            L"■ 全螢幕顯示\r\n"
            L"  ・按 F11 切換全螢幕\r\n"
            L"  ・按 Esc 返回正常檢視\r\n"
            L"  ・{menu.simple_mode}（X）：隱藏各列，僅保留側邊欄\r\n"
            L"  ・導覽列右側形似下方有分隔的視窗的按鈕，可以只隱藏檔案清單，讓資料夾樹延伸到底部。再按一次即可恢復。隱藏時仍可照常翻頁\r\n"
            L"  ・旁邊形似上方有分隔的視窗的按鈕，可以只隱藏檢視器工具列。再按一次即可恢復\r\n"
            L"  ・按兩下也可切換全螢幕（指定了操作的區域會執行該操作；預設僅中間可切換全螢幕）\r\n"
            L"\r\n"
            L"■ 列的顯示\r\n"
            L"  ・在設定的「{settings.display}」中可隱藏網址列和狀態列\r\n"
            L"  ・網址列（可輸入路徑跳轉）一開始是隱藏的。要顯示，請開啟「{settings.showaddress}」\r\n"
            L"  ・在同一處開啟「{settings.autohidetoolbar}」後，僅當游標移到右側畫面最上方時顯示工具列，圖片會佔滿整個右側畫面\r\n"
            L"\r\n"
            L"■ 頁面進度條\r\n"
            L"  ・游標移到檢視器底部時顯示進度條。點擊或拖曳可跳到該頁，並顯示該頁的小圖和頁碼\r\n"
            L"  ・可在設定的「{settings.display}」中透過「{settings.pagegauge}」關閉\r\n"
            L"  ・開啟「{settings.pagegaugealways}」後，檢視器底部會一直顯示細長的進度條和頁碼。圖片會顯示在其上方，不會重疊。播放影片或只有一張圖片時不顯示\r\n"
            L"\r\n"
            L"■ 隱藏游標\r\n"
            L"  ・滑鼠在影像上 3 秒不動時，游標和游標處的操作提示會消失。移動滑鼠即可恢復。隱藏期間仍可點擊和使用滾輪\r\n"
            L"  ・可在設定的「{settings.display}」中透過「{settings.hidecursor}」關閉\r\n"
            L"\r\n"
            L"■ 觸控操作\r\n"
            L"  ・雙指捏合縮放，橫向滑動切換上一頁/下一頁，放大時拖曳可移動圖片\r\n"
            L"\r\n"
            L"■ 自動翻頁\r\n"
            L"  ・用檢視器工具列的播放按鈕或 A 鍵開始・停止。右鍵點擊按鈕可選擇間隔（1〜60 秒）\r\n"
            L"  ・在選單中開啟「隨機播放」，每次從目前資料夾或壓縮檔中隨機選擇顯示（可能連續出現同一張，不會停止）。手動翻頁時仍按一般順序\r\n"
            L"  ・手動翻頁後仍繼續，等待時間重新計算。到達最後時依照「{settings.wrap}」（關閉時停止）\r\n"
            L"  ・在影片・音訊頁面和顯示縮圖清單時會等待，不翻頁\r\n"
            L"\r\n"
            L"■ {corr.title}\r\n"
            L"  ・按 E 鍵，或在設定的「{settings.display}」中按下「{corr.title}」的「{settings.correction.open}」即可開啟視窗。開啟時也能翻頁，變更會立即顯示。不會更動原檔案\r\n"
            L"  ・在「{corr.preset}」中選擇接近的一項，再用滑桿調整。在滑桿上按右鍵可將該項恢復為初始值。用「{corr.save}」可保留自己的設定\r\n"
            L"  ・按 Shift+E 開啟或關閉。勾選「{corr.own}」後，該書的數值會另外儲存\r\n"
            L"  ・工具列按鈕起初是隱藏的（可透過編輯工具列顯示）。對影片和縮圖無效\r\n"
            L"\r\n"
            L"■ {settings.aiupscale}\r\n"
            L"  ・使用的 AI 是「waifu2x」。它學習了大量插畫，會把圖片重繪為長寬各 2 倍，讓模糊的線條與文字變清晰，並去除 JPEG 雜訊。適合漫畫與插畫，照片的細微質感可能會消失\r\n"
            L"  ・僅對以大於原始尺寸顯示的圖片有效。小圖片請開啟「{settings.enlarge}」或放大顯示。比螢幕大的圖片是縮小顯示的，因此不會變化\r\n"
            L"  ・先顯示一般圖片，處理完成後再替換。在本機 GPU 上處理，不會傳送到網際網路。需要支援 Vulkan 的 GPU。不會更動原檔案\r\n"
            L"  ・對 PDF、影片、動態圖片、含透明部分的圖片以及超過約 420 萬像素的圖片無效。在設定的「{settings.tab.shortcuts}」中指定按鍵，即可比較開與關的效果\r\n"
            L"\r\n"
            L"■ 分離/放回檢視器\r\n"
            L"  ・用檢視器工具列最右側的按鈕，可將檢視器分離到獨立的視窗。關閉該視窗即可放回。在分離的視窗中，只有將游標移到最上方時才顯示工具列。在設定的「{settings.display}」中開啟「{settings.detachedtoolbar}」後會一直顯示（影片和全螢幕時除外）\r\n"},
        {L"help.text.tree",
            L"■ 四種模式\r\n"
            L"  ・一般模式: 顯示我的最愛、常用資料夾和磁碟機\r\n"
            L"  ・書架模式: 僅顯示您註冊的壓縮檔和資料夾\r\n"
            L"    可以建立書架進行整理\r\n"
            L"  ・歷史模式: 按時間倒序顯示以前開啟過的壓縮檔、影片和音訊\r\n"
            L"  ・★模式：依星級列出已評分的項目\r\n"
            L"  ・簡潔模式下，可用樹狀圖上方的小按鈕切換、開啟設定，也可以顯示檢視器工具列\r\n"
            L"  ・簡潔模式下隱藏側邊欄時，也可隱藏上方的小按鈕列（設定）。將游標移到視窗最上方即可顯示\r\n"
            L"  ・⤒ {ui.treetop}　○ {ui.treereveal}　⤓ {ui.treebottom}\r\n"
            L"\r\n"
            L"■ 我的最愛\r\n"
            L"  ・右鍵點擊資料夾或壓縮檔，選擇「{ctx.addfav}」\r\n"
            L"  ・要取消，請右鍵選擇「{ctx.removefav}」（檔案不會被刪除）\r\n"
            L"\r\n"
            L"■ 書架\r\n"
            L"  ・右鍵選擇「{ctx.addshelf}」，將項目加入所選書架\r\n"
            L"  ・右鍵點擊資料夾，選擇「{ctx.shelfascat}」，\r\n"
            L"    可一次加入其中的資料夾、壓縮檔和圖片\r\n"
            L"  ・這樣建立的書架會跟隨原資料夾：內容變更後，下次顯示書架時會自動更新\r\n"
            L"\r\n"
            L"■ 5 級星級評分\r\n"
            L"  ・將游標移到檢視器工具列的五顆星上並按一下，即可為正在檢視的書籍或圖片評 ★1〜5。再按一次相同的星數即可清除（Ctrl+1〜5、右鍵→「{ctx.rate}」也可以）\r\n"
            L"  ・按一下導覽列上的★按鈕會顯示★畫面，與書架形式相同，依星級分層排列。按一下其中的項目即可在原位置開啟。壓縮檔和 PDF 以整個壓縮檔為單位\r\n"
            L"  ・可在設定的「{settings.display}」中透過「{settings.starrating}」關閉。關閉後評分仍會保留\r\n"
            L"\r\n"
            L"■ NAS 和其他電腦（網路）\r\n"
            L"  ・展開樹中磁碟機下方的「{tree.network}」，即可列出同一網路中的 NAS 和電腦（全部找到可能需要約 30 秒）\r\n"
            L"  ・如果沒有列出，請點擊「{net.add}」，輸入 NAS 的名稱或 IP 位址。要移除，請按右鍵選擇「{net.remove}」\r\n"
            L"  ・需要密碼時會顯示 Windows 的輸入視窗。密碼不會儲存在 karikari 的設定中\r\n"
            L"  ・顯示「{net.offline}」時，收合後重新展開即可再次連線\r\n"
            L"\r\n"
            L"■ 篩選樹狀目錄\r\n"
            L"  ・在標題列的輸入框中輸入文字，只保留名稱中包含該文字的項目\r\n"
            L"  ・一般模式: 在已展開的資料夾中尋找（不尋找未展開的資料夾）\r\n"
            L"  ・書架模式: 在所有書架及其中的書中尋找\r\n"
            L"  ・符合的項目以粗體顯示。清空輸入框即可恢復\r\n"
            L"  ・切換模式時，輸入框會被清空\r\n"},
        {L"help.text.file",
            L"■ 檔案清單顯示\r\n"
            L"  ・使用頂部按鈕在清單檢視和格狀（縮圖）檢視之間切換\r\n"
            L"  ・在格狀檢視上按 Ctrl+滾輪，或按住滾輪並捲動，可變更縮圖大小\r\n"
            L"  ・{nav.hover}（P）：滑鼠停在圖片或壓縮檔上時顯示預覽\r\n"
            L"\r\n"
            L"■ 重新命名\r\n"
            L"  ・選擇檔案或資料夾後按 F2 即可就地編輯名稱\r\n"
            L"\r\n"
            L"■ 刪除檔案\r\n"
            L"  ・按 Delete 鍵或使用右鍵選單刪除\r\n"
            L"  ・刪除的檔案會移至資源回收筒。在無法使用資源回收筒的位置（如網路磁碟機），\r\n"
            L"    會先確認是否永久刪除\r\n"
            L"\r\n"
            L"■ 篩選檔案\r\n"
            L"  ・在檔案清單上方的輸入欄位中輸入文字，\r\n"
            L"    只顯示名稱相符的檔案\r\n"
            L"\r\n"
            L"■ 搜尋子資料夾（深度篩選）\r\n"
            L"  ・按樹狀篩選框右側的放大鏡按鈕（Ctrl+Shift+F），篩選框會進行深度搜尋。再按一次恢復\r\n"
            L"  ・在框中輸入名稱的一部分並按 Enter，會走訪樹狀中所選資料夾下的所有資料夾（不搜尋壓縮檔內部）\r\n"
            L"  ・樹狀只顯示到該資料夾的路徑，以及名稱符合的資料夾・壓縮檔・圖片・影片，符合項目為粗體\r\n"
            L"  ・點一列即可像一般樹狀一樣開啟（圖片會開啟其資料夾並顯示該圖片）\r\n"
            L"  ・在資料夾上按右鍵並選擇「在此資料夾中搜尋…」，也可從該資料夾搜尋\r\n"
            L"  ・以空格分隔的詞須全部包含。按 Esc 停止，清空輸入框則恢復原本的樹狀\r\n"},
        {L"help.text.settings",
            L"  ・語言和佈景主題（{settings.theme.light} / {settings.theme.dark}）選擇後立即切換，\r\n"
            L"    按「{settings.ok}」後儲存\r\n"
            L"  ・其他設定在按「{settings.ok}」後生效\r\n"
            L"\r\n"
            L"■ 變更鍵盤快捷鍵\r\n"
            L"  ・在設定畫面的「{settings.tab.shortcuts}」標籤頁中可自訂所有操作的按鍵\r\n"
            L"  ・可以為一個操作指定多個按鍵\r\n"
            L"  ・也可指派滑鼠按鍵、滾輪、F13-F24 和媒體鍵\r\n"
            L"\r\n"
            L"■ 變更滑鼠手勢\r\n"
            L"  ・在「{settings.tab.gesture}」分頁中可新增、修改、刪除手勢。可直接繪製或用箭頭按鈕輸入\r\n"
            L"  ・還可選擇使用的按鍵（右鍵/左鍵）、是否顯示軌跡及其顏色\r\n"
            L"  ・右側（檢視器和清單）的右鍵選單預設不顯示，可在此分頁中開啟\r\n"
            L"\r\n"
            L"■ 選擇和重新排列工具列按鈕\r\n"
            L"  ・在「{settings.display}」分頁的「{settings.toolbarbuttons}」中按下「{toolbar.edit}」，會儲存並關閉設定，然後開始編輯\r\n"
            L"  ・拖曳按鈕即可移動。在工具列上按右鍵可選擇顯示或隱藏（「{toolbar.reset}」也在這裡）\r\n"
            L"  ・完成後請按「{toolbar.done}」或 Esc 鍵\r\n"},
    };
}

static void LoadKo()
{
    g_strings = {
        {L"tree.desktop",    L"바탕 화면"},
        {L"tree.downloads",  L"다운로드"},
        {L"tree.documents",  L"문서"},
        {L"tree.pictures",   L"사진"},
        {L"tree.videos",     L"동영상"},
        {L"tree.music",      L"음악"},
        {L"tree.localdisk",  L"로컬 디스크"},
        {L"tree.network", L"네트워크"},
        {L"net.searching", L"찾는 중…"},
        {L"net.none", L"찾지 못했습니다"},
        {L"net.add", L"NAS 또는 공유 폴더 추가…"},
        {L"net.rescan", L"다시 찾기"},
        {L"net.remove", L"목록에서 제거"},
        {L"net.addtitle", L"NAS 또는 공유 폴더 추가"},
        {L"net.prompt", L"NAS 이름 또는 IP 주소 (예: 192.168.1.10)"},
        {L"net.badname", L"사용할 수 없는 이름입니다"},
        {L"net.offline", L"연결할 수 없습니다"},
        {L"net.denied", L"액세스할 수 없습니다"},
        {L"list.name",       L"이름"},
        {L"list.size",       L"크기"},
        {L"list.type",       L"유형"},
        {L"list.date",       L"수정한 날짜"},
        {L"list.filter",     L"필터"},
        {L"type.folder",     L"폴더"},
        {L"type.file",       L"파일"},
        {L"type.jpeg",       L"JPEG 이미지"},
        {L"type.png",        L"PNG 이미지"},
        {L"type.svg",        L"SVG 이미지"},
        {L"type.psd",        L"PSD 이미지"},
        {L"type.gif",        L"GIF 이미지"},
        {L"type.bmp",        L"BMP 이미지"},
        {L"type.webp",       L"WebP 이미지"},
        {L"type.avif",       L"AVIF 이미지"},
        {L"type.tiff",       L"TIFF 이미지"},
        {L"type.ico",        L"아이콘"},
        {L"type.zip",        L"ZIP 압축 파일"},
        {L"type.7z",         L"7z 압축 파일"},
        {L"type.rar",        L"RAR 압축 파일"},
        {L"type.lzh",        L"LZH 압축 파일"},
        {L"type.pdf",        L"PDF 문서"},
        {L"type.epub",       L"EPUB 전자책"},
        {L"ctx.fullscreen",      L"전체 화면"},
        {L"ctx.copyimage",       L"이미지 복사"},
        {L"ctx.copypath",        L"경로 복사"},
        {L"ctx.copyparentpath",  L"상위 폴더 경로 복사"},
        {L"ctx.openassoc",       L"기본 앱으로 열기"},
        {L"ctx.explorer",        L"탐색기에서 표시"},
        {L"ctx.addfav",          L"즐겨찾기에 추가"},
        {L"ctx.removefav",       L"즐겨찾기에서 제거"},
        {L"ctx.removehistory",   L"기록에서 제거"},
        {L"ui.stars",          L"별표"},
        {L"settings.toolbarbuttons", L"화면 위쪽의 버튼 바꾸기"},
        {L"toolbar.edit", L"바꾸기..."},
        {L"corr.title", L"이미지 보정"},
        {L"corr.on", L"보정 사용"},
        {L"corr.own", L"이 책에만 따로 설정"},
        {L"corr.preset", L"프리셋"},
        {L"corr.preset.custom", L"(직접 조정)"},
        {L"corr.preset.none", L"보정 없음"},
        {L"corr.preset.line", L"흐린 선을 또렷하게"},
        {L"corr.preset.yellow", L"누렇게 바랜 책"},
        {L"corr.preset.dark", L"어두운 스캔"},
        {L"corr.preset.night", L"야간용"},
        {L"corr.save", L"저장..."},
        {L"corr.savename", L"프리셋 이름"},
        {L"corr.delete", L"삭제"},
        {L"corr.tab.basic", L"기본"},
        {L"corr.tab.color", L"색"},
        {L"corr.tab.tone", L"명암"},
        {L"corr.tab.edge", L"윤곽"},
        {L"corr.auto", L"자동 보정"},
        {L"corr.brightness", L"밝기"},
        {L"corr.contrast", L"대비"},
        {L"corr.sharpen", L"선명하게"},
        {L"corr.gray", L"흑백으로"},
        {L"corr.tone", L"색"},
        {L"corr.tone.color", L"그대로"},
        {L"corr.tone.gray", L"흑백"},
        {L"corr.tone.sepia", L"세피아"},
        {L"corr.paper", L"누런색 제거"},
        {L"corr.temperature", L"색온도"},
        {L"corr.saturation", L"채도"},
        {L"corr.invert", L"명암 반전"},
        {L"corr.gamma", L"감마"},
        {L"corr.inblack", L"입력 검정"},
        {L"corr.inwhite", L"입력 흰색"},
        {L"corr.outblack", L"출력 검정"},
        {L"corr.outwhite", L"출력 흰색"},
        {L"corr.curve", L"톤 곡선"},
        {L"corr.ch.all", L"전체"},
        {L"corr.ch.red", L"빨강"},
        {L"corr.ch.green", L"초록"},
        {L"corr.ch.blue", L"파랑"},
        {L"corr.curvereset", L"곡선 초기화"},
        {L"corr.curvenote", L"선을 클릭하면 점이 추가되고, 끌어서 옮길 수 있습니다. 점을 오른쪽 클릭하면 삭제됩니다. 회색 그래프는 현재 페이지의 밝기 분포입니다"},
        {L"corr.radius", L"반경"},
        {L"corr.threshold", L"임계값"},
        {L"corr.blur", L"흐림"},
        {L"corr.compare", L"누르는 동안 원본"},
        {L"corr.reset", L"되돌리기"},
        {L"corr.close", L"닫기"},
        {L"settings.correction.open", L"열기..."},
        {L"kb.correction", L"이미지 보정 창"},
        {L"kb.correction_toggle", L"이미지 보정 켜기/끄기"},
        {L"settings.toolbarbuttons.note", L"쓰지 않는 버튼을 숨기거나 순서를 바꿀 수 있습니다. 누르면 이 설정 창이 닫히고(바꾼 설정은 저장됩니다) 방법이 화면에 표시됩니다"},
        {L"settings.correction.note", L"흐린 선, 누렇게 변한 페이지, 어두운 스캔을 보기 쉽게 합니다. 원본 파일은 바뀌지 않습니다"},
        {L"toolbar.help.title", L"도구 모음 버튼 편집 중"},
        {L"toolbar.help", L"• 옮기기: 버튼을 왼쪽 버튼으로 끌기 (양쪽 끝 어디로든 가능)\n• 숨기기 / 표시: 도구 모음을 오른쪽 클릭하고 체크 바꾸기\n• 되돌리기: 오른쪽 클릭 메뉴의 \"기본 버튼으로 되돌리기\"\n\n끝나면 아래 버튼이나 Esc 키를 누르세요"},
        {L"toolbar.done", L"편집 끝내기"},
        {L"toolbar.zoomnumber", L"확대율 숫자"},
        {L"toolbar.pagenumber", L"페이지 번호"},
        {L"toolbar.reset", L"기본 버튼으로 되돌리기"},
        {L"toolbar.arrangetip", L"끌어서 순서 바꾸기, 오른쪽 클릭으로 표시/숨기기 (Esc로 종료)"},
        {L"viewer.detach",     L"뷰어를 별도 창으로 분리"},
        {L"viewer.attach",     L"뷰어를 메인 창으로 되돌리기"},
        {L"ctx.removestar",    L"별표 해제"},
        {L"stars.unrated", L"별점 없음"},
        {L"ctx.rate", L"별점 매기기"},
        {L"ctx.rateclear", L"별점 지우기"},
        {L"status.ratingRemoved", L"별점을 지웠습니다"},
        {L"stars.empty",       L"아직 항목이 없습니다 (뷰어 위의 별로 매길 수 있습니다)"},
        {L"history.empty",     L"아직 기록이 없습니다"},
        {L"dlg.starsclear",    L"모든 별표를 해제하시겠습니까?"},
        {L"ctx.removemissingstars", L"찾을 수 없는 별표 해제 (%d개)"},
        {L"dlg.removemissingstars", L"파일을 찾을 수 없는 별표 %d개를 해제하시겠습니까?"},
        {L"shelf.empty",         L"이 책장에는 아직 책이 없습니다"},
        {L"shelf.books",         L"%d권"},
        {L"folder.empty",        L"이 폴더는 비어 있습니다"},
        {L"shelf.none",          L"아직 책장이 없습니다"},
        {L"ctx.rename",          L"이름 바꾸기"},
        {L"ctx.delete",          L"삭제"},
        {L"ctx.properties",      L"속성"},
        {L"open.media", L"이미지, 압축 파일, 동영상, 오디오"},
        {L"open.all", L"모든 파일"},
        {L"dlg.confirm",    L"확인"},
        {L"dlg.delete",     L"\"%s\"을(를) 삭제하시겠습니까?"},
        {L"dlg.settings",   L"설정"},
        {L"status.cantplay",     L"재생할 수 없습니다 (libmpv-2.dll을 배치하세요)"},
        {L"status.cantopen",     L"압축 파일을 열 수 없습니다 (7z.dll을 찾을 수 없거나 지원하지 않는 형식)"},
        {L"notice.extract",      L"zip 파일의 압축을 모두 푼 다음 실행해 주세요.\n\nzip 안에서 바로 실행하면 필요한 파일을 불러올 수 없어 압축 파일과 동영상을 열 수 없고, 설정도 유지되지 않습니다."},
        {L"notice.missing",      L"필요한 파일을 불러올 수 없어 압축 파일을 열 수 없습니다.\nkarikari.exe와 같은 폴더에 넣어 주세요."},
        {L"status.loading",      L"로딩 중..."},
        {L"status.loadfailed", L"이미지를 불러올 수 없음 (손상 또는 미지원 형식)"},
        {L"status.encrypted", L"암호가 걸린 압축 파일은 지원하지 않습니다"},
        {L"status.nofiles", L"표시할 수 있는 파일이 없습니다"},
        {L"status.notfound", L"파일을 찾을 수 없습니다"},
        {L"viewer.zone.prevpage", L"이전 페이지"},
        {L"viewer.zone.nextpage", L"다음 페이지"},
        {L"viewer.zone.prevbook", L"이전 압축 파일"},
        {L"viewer.zone.nextbook", L"다음 압축 파일"},
        {L"viewer.zone.prevfolder", L"이전 폴더"},
        {L"viewer.zone.nextfolder", L"다음 폴더"},
        {L"status.nospace", L"디스크 공간이 부족하여 안쪽 압축 파일을 열 수 없습니다"},
        {L"nav.history",    L"기록"},
        {L"nav.favorites",  L"즐겨찾기"},
        {L"ui.folder",      L"폴더"},
        {L"ui.treetop",     L"맨 위로"},
        {L"ui.treebottom",  L"맨 아래로"},
        {L"ui.treereveal",  L"현재 위치 표시"},
        {L"ui.address",     L" 주소(A)"},
        {L"ui.bookshelf",   L"서재"},
        {L"ui.history",     L"기록"},
        {L"ui.settings",    L"설정"},
        {L"ui.help",        L"도움말"},
        {L"nav.back",       L"뒤로"},
        {L"nav.forward",    L"앞으로"},
        {L"nav.up",         L"위로"},
        {L"nav.simple_viewertb", L"뷰어 도구 모음 표시 (심플 모드)"},
        {L"nav.refresh",    L"새로고침"},
        {L"nav.list",       L"목록 보기"},
        {L"nav.grid",       L"그리드 보기"},
        {L"nav.hover",      L"호버 미리보기"},
        {L"nav.toggle_bars", L"바 숨기기"},
        {L"nav.toggle_sidebar", L"사이드바 숨기기"},
        {L"nav.toggle_viewertb", L"뷰어 도구 모음 숨기기"},
        {L"nav.toggle_navbar", L"내비게이션 바 숨기기"},
        {L"nav.toggle_addressbar", L"주소 표시줄 전환"},
        {L"menu.open",        L"열기..."},
        {L"menu.open_folder", L"폴더 열기..."},
        {L"menu.simple_mode", L"심플 모드"},
        {L"kb.fit_window",  L"창에 맞추기"},
        {L"kb.fit_width",   L"너비에 맞추기"},
        {L"kb.fit_height",  L"높이에 맞추기"},
        {L"kb.original",    L"원본 크기"},
        {L"kb.zoom_in",     L"확대"},
        {L"kb.zoom_out",    L"축소"},
        {L"kb.view_auto",   L"자동"},
        {L"kb.view_single", L"단일 페이지"},
        {L"kb.view_spread", L"양면"},
        {L"kb.binding",     L"제본 방향"},
        {L"kb.rotate",      L"시계 방향 회전"},
        {L"kb.prev_page",      L"이전 페이지"},
        {L"kb.next_page",      L"다음 페이지"},
        {L"kb.first_page",     L"첫 페이지"},
        {L"kb.last_page",      L"마지막 페이지"},
        {L"kb.prev_archive",   L"이전 아카이브"},
        {L"kb.next_archive",   L"다음 아카이브"},
        {L"kb.nav_back",       L"뒤로"},
        {L"kb.nav_forward",    L"앞으로"},
        {L"kb.nav_up",         L"상위 폴더"},
        {L"kb.open_item",      L"열기/확장"},
        {L"kb.fullscreen",     L"전체화면 전환"},
        {L"kb.zoom_reset",     L"확대/축소 재설정"},
        {L"kb.copy_image",     L"이미지 복사"},
        {L"kb.rotate_ccw",     L"반시계 방향 회전"},
        {L"kb.rename",         L"이름 바꾸기"},
        {L"kb.delete_file",    L"파일 삭제"},
        {L"kb.play_pause",     L"재생/일시정지"},
        {L"kb.refresh",        L"새로고침"},
        {L"kb.help",           L"도움말"},
        {L"kb.escape",         L"전체화면 종료"},
        {L"kb.bookshelf",      L"책장 전환"},
        {L"kb.history",        L"히스토리 전환"},
        {L"kb.stars",         L"별표 전환"},
        {L"kb.keep_zoom",     L"확대율 유지"},
        {L"kb.simple_viewer_toolbar", L"뷰어 도구 모음 표시 (심플 모드)"},
        {L"kb.list_view",      L"목록 보기"},
        {L"kb.grid_view",      L"그리드 보기"},
        {L"kb.hover_preview",  L"호버 미리보기"},
        {L"kb.settings",       L"설정"},
        {L"kb.view_cycle",     L"보기 모드 전환"},
        {L"kb.image_only",    L"이미지만 표시 (심플 모드 + 사이드바 숨기기)"},
        {L"kb.page_list",     L"썸네일 목록"},
        {L"kb.search",     L"깊은 필터"},
        {L"ui.search",     L"깊은 필터 (하위 폴더까지 검색)"},
        {L"search.cue",     L"「%s」 아래를 깊이 검색…"},
        {L"search.running",     L"검색 중…"},
        {L"search.count",     L"%d개"},
        {L"search.limit",     L"%d개 (상한)"},
        {L"ctx.searchhere",     L"이 폴더에서 검색…"},
        {L"kb.slideshow",     L"자동 페이지 넘기기"},
        {L"kb.detach_viewer",  L"뷰어 분리/되돌리기"},
        {L"kb.rate_1", L"별점 1점 매기기/지우기"},
        {L"kb.rate_2", L"별점 2점 매기기/지우기"},
        {L"kb.rate_3", L"별점 3점 매기기/지우기"},
        {L"kb.rate_4", L"별점 4점 매기기/지우기"},
        {L"kb.rate_5", L"별점 5점 매기기/지우기"},
        {L"kb.slideshow_shuffle",     L"자동 페이지 넘기기 셔플"},
        {L"slideshow.shuffle",     L"셔플(무작위로 표시)"},
        {L"slideshow.interval",     L"자동 페이지 넘기기 간격"},
        {L"slideshow.seconds",     L"%d초"},
        {L"slideshow.second1",     L"%d초"},
        {L"slideshow.tip",     L"오른쪽 클릭으로 간격 선택"},
        {L"kb.bind_ltr",       L"왼쪽 제본"},
        {L"kb.bind_rtl",       L"오른쪽 제본"},
        {L"ctx.addshelf",       L"서재에 추가"},
        {L"ctx.removeshelf",    L"서재에서 제거"},
        {L"ctx.newshelf",       L"새 서재 만들기..."},
        {L"ctx.shelfascat",     L"폴더를 서재로 추가"},
        {L"ctx.shelfname",      L"새 서재 만들기"},
        {L"ctx.shelfprompt",    L"서재 이름을 입력하세요:"},
        {L"ctx.deleteshelf",    L"이 서재 삭제"},
        {L"sort.asc",           L"오름차순"},
        {L"sort.desc",          L"내림차순"},
        {L"ui.clearall",        L"전체 삭제"},
        {L"ui.renamethis",      L"이름 바꾸기"},
        {L"ui.filter",          L"필터..."},
        {L"edit.undo", L"실행 취소"},
        {L"edit.cut", L"잘라내기"},
        {L"edit.copy", L"복사"},
        {L"edit.paste", L"붙여넣기"},
        {L"edit.delete", L"삭제"},
        {L"edit.selectall", L"모두 선택"},
        {L"drive.network",      L"네트워크 드라이브"},
        {L"drive.removable",    L"이동식 디스크"},
        {L"drive.cdrom",        L"CD/DVD 드라이브"},
        {L"drive.local",        L"로컬 디스크"},
        {L"media.repeat.off",   L"반복: 끔"},
        {L"media.repeat.one",   L"반복: 이 파일"},
        {L"media.repeat.next",  L"반복: 다음 동영상·음악 이어서 재생"},
        {L"media.autoplay",     L"자동 재생"},
        {L"media.speed",        L"재생 속도"},
        {L"media.volume",       L"음량"},
        {L"dlg.bookshelfclear", L"서재의 모든 항목을 삭제하시겠습니까?"},
        {L"dlg.shelfdelete", L"이 서재를 삭제하시겠습니까? (파일 자체는 삭제되지 않습니다)"},
        {L"dlg.historyclear",   L"모든 기록을 삭제하시겠습니까?"},
        {L"group.today",        L"오늘"},
        {L"group.yesterday",    L"어제"},
        {L"group.thisweek",     L"이번 주"},
        {L"group.lastweek",     L"지난 주"},
        {L"group.older",        L"이전"},
        // 설정 대화상자
        {L"settings.tab.general",   L"일반"},
        {L"settings.tab.shortcuts", L"단축키"},
        {L"settings.nav",           L"탐색"},
        {L"settings.wrap",          L"끝에서 처음으로 순환"},
        {L"settings.spreadfirst",   L"양면 모드에서 첫 페이지 단독 표시"},
        {L"settings.spreadfirst.note", L"두 쪽 보기일 때 1페이지(표지)만 한 장으로 보여 줍니다"},
        {L"settings.reversepage",   L"페이지 버튼과 화면 클릭의 좌우에서 오른쪽을 다음 페이지로"},
        {L"settings.clickzones",    L"이미지 클릭으로 조작"},
        {L"settings.zonemore", L"영역 늘리기(가장자리 20개)"},
        {L"settings.gesture",      L"마우스 제스처 사용"},
        {L"settings.gesturetrail", L"제스처 궤적 표시"},
        {L"settings.gesturecolor", L"궤적 색"},
        {L"settings.gesturecolor.orange", L"주황"},
        {L"settings.gesturecolor.green", L"초록"},
        {L"settings.gesturecolor.cyan", L"청록"},
        {L"settings.gesturecolor.red", L"빨강"},
        {L"settings.gesturecolor.yellow", L"노랑"},
        {L"settings.gesturecolor.system", L"Windows 강조 색"},
        {L"settings.viewermenu", L"오른쪽 화면(뷰어와 목록)에서 오른쪽 클릭 메뉴 표시"},
        {L"settings.gesturebutton", L"제스처 버튼"},
        {L"settings.gesturebutton.right", L"오른쪽 버튼"},
        {L"settings.gesturebutton.left", L"왼쪽 버튼 (뷰어만)"},
        {L"settings.gesturebutton.both", L"오른쪽과 왼쪽 (왼쪽은 뷰어만)"},
        {L"settings.tab.gesture", L"마우스 제스처"},
        {L"settings.tab.click", L"화면 클릭 조작"},
        {L"settings.zone.none", L"없음"},
        {L"settings.zone.help", L"이미지를 여러 영역으로 나누고, 가운데를 제외한 영역마다 왼쪽 클릭 동작을 고를 수 있습니다. 가운데는 더블 클릭으로 전체 화면, 드래그로 이동입니다."},
        {L"settings.zone.edge", L"조작 영역의 크기(%). 작게 하면 좌우와 위아래의 조작 영역이 좁아지고, 아무것도 하지 않는 가운데가 넓어집니다"},
        {L"settings.zone.prevbook", L"이전 압축 파일·폴더"},
        {L"settings.zone.nextbook", L"다음 압축 파일·폴더"},
        {L"settings.gesture.add", L"추가"},
        {L"settings.gesture.edit", L"변경"},
        {L"settings.gesture.remove", L"삭제"},
        {L"settings.gesture.reset", L"제스처 초기화"},
        {L"settings.gesture.draw", L"여기서 마우스 버튼을 누른 채 드래그해서 그리세요"},
        {L"settings.gesture.clear", L"지우기"},
        {L"settings.gesture.title", L"제스처 편집"},
        {L"settings.gesture.limit", L"최대 4획. 같은 방향을 연속으로 그릴 수 없습니다"},
        {L"settings.fileload",      L"파일 로드"},
        {L"settings.recursive",     L"하위 폴더 이미지 표시"},
        {L"settings.recursive.note", L"폴더를 열 때 그 안의 하위 폴더 이미지도 함께 목록에 나열합니다"},
        {L"settings.media",         L"미디어"},
        {L"settings.autoplay",      L"자동 재생"},
        {L"settings.perf",          L"성능"},
        {L"settings.memsection",    L"메모리"},
        {L"settings.cache",         L"캐시 메모리 제한"},
        {L"settings.cache.note", L"미리 읽은 이미지를 기억해 두는 메모리 상한입니다. 클수록 앞 페이지로 돌아갈 때 빨리 나옵니다"},
        {L"settings.thumbdisksection", L"썸네일 저장"},
        {L"settings.thumbdisk",     L"압축 파일·폴더 표지를 디스크에 저장 (다음부터 더 빨리 표시)"},
        {L"settings.thumbdiskmb",   L"한도 (MB)"},
        {L"settings.thumbdiskused", L"사용량: %s"},
        {L"settings.thumbdiskclear",L"저장된 썸네일 삭제"},
        {L"settings.thumbdisknote",  L"한도를 넘으면 가장 오래 사용하지 않은 것부터 자동으로 삭제합니다."},
        {L"settings.thumbdiskclearconfirm", L"저장된 썸네일(%s)을 모두 삭제하시겠습니까?\n\n원본 이미지와 압축 파일은 삭제되지 않습니다.\n썸네일은 다음에 표시할 때 다시 만들어집니다(그때는 시간이 조금 걸립니다)."},
        {L"settings.display",       L"표시"},
        {L"settings.uisection", L"UI 표시"},
        {L"settings.enlarge",       L"창에 맞춤 모드에서 작은 이미지도 확대"},
        {L"settings.archivelist",   L"압축 파일을 열면 썸네일 목록 표시"},
        {L"settings.keepzoom",      L"페이지를 넘겨도 배율 유지 (다음 페이지는 읽기 시작 위치부터 표시)"},
        {L"settings.keeprotation",  L"같은 책이나 폴더 안에서는 이미지 회전 유지"},
        {L"settings.theme", L"테마"},
        {L"settings.theme.light", L"라이트"},
        {L"settings.theme.dark", L"다크"},
        {L"settings.checkupdate", L"시작할 때 업데이트 확인"},
        {L"settings.language", L"언어"},
        {L"settings.updates", L"업데이트"},
        {L"notice.openfail", L"브라우저를 열 수 없습니다. 다음 페이지를 열어 주세요."},
        {L"notice.copyurl", L"URL 복사"},
        {L"settings.threshold",     L"세로로 볼 비율 (너비÷높이)"},
        {L"settings.threshold.note", L"표시가 「자동」일 때, 너비÷높이가 이 값 이하인 페이지를 세로로 보고 두 장을 나란히 보여 줍니다"},
        {L"settings.thumbsize",     L"그리드 썸네일 크기"},
        {L"settings.thumbsize.note", L"그리드 표시(썸네일 목록)의 이미지 크기입니다"},
        {L"settings.previewsize",   L"호버 미리보기 크기"},
        {L"settings.previewsize.note", L"내비게이션 바의 미리 보기가 켜져 있을 때, 트리나 목록의 이미지·압축 파일에 커서를 올리면 나오는 미리 보기의 크기입니다"},
        {L"settings.fontsize",      L"글꼴 크기"},
        {L"settings.fontsize.note", L"트리·파일 목록·기록·상태 표시줄 등 왼쪽과 아래쪽 글자의 크기입니다"},
        {L"settings.navbarscale",      L"내비게이션 바 버튼 크기 (%)"},
        {L"settings.navbarscale.note", L"맨 위 줄(뒤로·앞으로·책장·설정 등) 버튼의 크기입니다. 50〜100이며, 100이 원래 크기입니다"},
        {L"settings.showaddress",   L"주소 표시줄 표시"},
        {L"settings.showstatus",    L"상태 표시줄 표시"},
        {L"settings.autohidetoolbar", L"커서를 올렸을 때만 뷰어 도구 모음 표시"},
        {L"settings.detachedtoolbar", L"분리한 창에서도 도구 모음을 항상 표시"},
        {L"settings.hidefilelist", L"파일 목록만 숨기기(트리 넓히기)"},
        {L"settings.simplehidesidenav", L"심플 모드에서 사이드바를 숨기면 위쪽의 작은 버튼 줄도 숨기기"},
        {L"settings.simplehidesidenav.note", L"창 맨 위로 커서를 가져가면 이미지 위에 그 줄을 표시합니다"},
        {L"settings.pagegauge",       L"커서를 뷰어 아래쪽으로 가져가면 페이지 게이지 표시"},
        {L"settings.pagegaugealways", L"페이지 게이지를 항상 표시(이미지와 겹치지 않음)"},
        {L"settings.hidecursor",      L"이미지 위에서 마우스를 움직이지 않으면 커서 숨기기"},
        {L"settings.aisection", L"AI"},
        {L"settings.aiupscale", L"확대 표시되는 이미지를 AI로 고화질화"},
        {L"settings.aiupscale.note", L"만화와 일러스트용 이미지 확대 AI 'waifu2x'가 가로세로 2배로 다시 그려 선과 글자를 또렷하게 하고 JPEG 노이즈를 없앱니다. 이 PC의 GPU로 처리하며 이미지를 외부로 보내지 않습니다. 원본 파일은 바뀌지 않습니다. 원래 크기보다 크게 표시한 이미지에만 적용됩니다"},
        {L"status.ainotavailable", L"이 PC에서는 AI 고화질화를 사용할 수 없습니다"},
        {L"settings.starrating", L"5단계 별점 사용"},
        {L"settings.starrating.note", L"켜면 도구 모음의 별을 클릭하여 책과 이미지에 ★1~5를 매길 수 있습니다. 별점을 매긴 항목은 ★ 화면에 별 개수별로 정리됩니다"},
        {L"settings.action",        L"동작"},
        {L"settings.key",           L"키"},
        {L"settings.addkey",        L"입력 추가..."},
        {L"settings.removekey",     L"입력 삭제"},
        {L"settings.resetkeys",     L"단축키 초기화"},
        {L"settings.resetall",      L"모든 설정 초기화"},
        {L"settings.ok",            L"확인"},
        {L"settings.cancel",        L"취소"},
        {L"settings.resetconfirm",  L"모든 설정을 초기화하시겠습니까?"},
        {L"settings.keycapture",    L"키 입력"},
        {L"settings.keyprompt",     L"키나 마우스 버튼을 누르거나 휠을 돌리세요.\n\n더블 클릭과 Ctrl / Shift / Alt + 왼쪽/오른쪽 클릭은\n이 창 안에서 하세요."},
        {L"input.left", L"왼쪽 클릭"},
        {L"input.right", L"오른쪽 클릭"},
        {L"input.middle", L"가운데 버튼"},
        {L"input.x1", L"측면 버튼(뒤로)"},
        {L"input.x2", L"측면 버튼(앞으로)"},
        {L"input.wheel_up", L"휠 위로"},
        {L"input.wheel_down", L"휠 아래로"},
        {L"input.tilt_left", L"휠 왼쪽 기울임"},
        {L"input.tilt_right", L"휠 오른쪽 기울임"},
        {L"input.mid_wheel_up", L"가운데 버튼+휠 위"},
        {L"input.mid_wheel_down", L"가운데 버튼+휠 아래"},
        {L"input.dblclick", L"더블 클릭"},
        {L"input.gesture", L"제스처"},
        {L"gesture.none", L"(없음)"},
        {L"settings.keyprompt.gesture", L"오른쪽 버튼을 누른 채 드래그하면 마우스 제스처로 등록됩니다."},
        {L"kb.zoom_in_smooth", L"부드럽게 확대"},
        {L"kb.zoom_out_smooth", L"부드럽게 축소"},
        {L"settings.keyconflict", L"이 입력은 위 동작에 이미 할당되어 있습니다. 다시 할당할까요?"},
        // 도움말 대화상자
        {L"help.title",         L"도움말 - karikari 사용법"},
        {L"help.tab.basic",     L"기본 조작"},
        {L"help.tab.view",      L"보기 모드"},
        {L"help.tab.tree",      L"트리 보기"},
        {L"help.tab.file",      L"파일 작업"},
        {L"help.tab.settings",  L"설정"},
        {L"help.tab.about",     L"정보"},
        {L"help.version",       L"버전 1.0.0"},
        {L"help.subtitle",      L"이미지・동영상・아카이브 뷰어"},
        {L"help.authorlabel",   L"제작자:"},
        {L"help.authorname",    L"shimao"},
        {L"help.desclabel",     L"설명:"},
        {L"help.desc1",         L"ZIP/RAR/7z 아카이브를 직접 열람. 펼침 보기와 동영상 재생 지원."},
        {L"help.desc2",         L""},
        {L"help.close",         L"닫기"},
        {L"help.checkupdate",    L"업데이트 확인"},
        {L"help.update.checking", L"확인 중..."},
        {L"help.update.latest",  L"최신 버전입니다"},
        {L"help.update.available", L"v%s 사용 가능"},
        {L"update.popup", L"새 버전 %s 이(가) 있습니다.\n다운로드 페이지를 여시겠습니까?"},
        {L"help.update.error",   L"업데이트를 확인할 수 없습니다"},
        {L"help.update.download", L"다운로드"},
        {L"help.text.basic",
            L"■ 이미지 보기\r\n"
            L"  ・왼쪽의 트리나 파일 목록에서 폴더 또는 압축 파일을 선택하여 열 수 있습니다\r\n"
            L"  ・← → 키 또는 마우스 휠로 페이지를 넘길 수 있습니다\r\n"
            L"  ・Home / End를 눌러 첫 페이지 또는 마지막 페이지로 이동합니다\r\n"
            L"  ・「{settings.clickzones}」는 처음부터 켜져 있습니다 (뷰어 도구 모음의 커서 버튼으로 전환). 이미지를 13개 영역으로 나누어 영역마다 동작이 정해져 있습니다\r\n"
            L"  ・「{settings.tab.click}」 탭의 「{settings.zonemore}」를 켜면 위아래 줄은 7개, 좌우 열은 위・가운데・아래 3개씩이 되어 가장자리가 20개 영역이 됩니다(추가된 영역은 처음에 「{settings.zone.none}」). 추가된 영역을 「{settings.zone.none}」으로 두면 그 부분은 옆의 가운데 버튼에 포함됩니다\r\n"
            L"  ・「{settings.tab.click}」 탭의 「조작 영역의 크기」로 좌우와 위아래의 조작 영역을 한꺼번에 좁힐 수 있습니다(5〜25%. 19이 기본. 옆의 그림으로 크기를 알 수 있습니다)\r\n"
            L"  ・기본값: 좌우는 페이지 (왼쪽이 다음), 왼쪽 위/오른쪽 위 모서리는 마지막/첫 페이지, 위아래 가운데는 이전/다음 압축 파일·폴더, 위쪽 안쪽은 「{kb.image_only}」와 상위 폴더로, 아래 줄은 책장·기록·썸네일 목록·★\r\n"
            L"  ・「{settings.reversepage}」를 켜면 페이지와 첫/마지막 페이지의 좌우가 반대가 됩니다\r\n"
            L"  ・설정의 「{settings.tab.click}」 탭에서 가운데를 제외한 영역마다 동작을 각각 바꿀 수 있습니다 (가운데를 더블 클릭하면 전체 화면)\r\n"
            L"  ・도움말의 키는 기본값이며 설정의 「{settings.tab.shortcuts}」에서 바꿀 수 있습니다\r\n"
            L"\r\n"
            L"■ 압축 파일 열기\r\n"
            L"  ・ZIP, 7z, RAR, TAR (tar.gz 등 포함), CBZ, CBR, CB7, CBT, LZH 압축 파일을 지원합니다\r\n"
            L"  ・PDF와 이미지 EPUB도 압축 파일처럼 한 권의 책으로 열 수 있습니다\r\n"
            L"  ・압축 파일을 연 상태에서 ↑ ↓ 키로 같은 폴더의 이전/다음 압축 파일로 이동합니다\r\n"
            L"  ・전체 화면으로 폴더를 볼 때는 ↑ ↓ 키로 이전/다음 폴더로 이동합니다\r\n"
            L"\r\n"
            L"■ 동영상 및 오디오 재생\r\n"
            L"  ・Space 키로 재생/일시정지를 전환합니다\r\n"
            L"  ・재생 바의 「A」 버튼으로 자동 재생 켜기/끄기를 전환합니다\r\n"
            L"  ・재생 바의 반복 버튼은 누를 때마다 끔, 이 파일 반복, 같은 폴더·압축 파일의 다음 동영상·음악 이어서 재생으로 바뀝니다. 「{settings.wrap}」가 켜져 있으면 마지막 다음에 처음으로 돌아갑니다\r\n"
            L"\r\n"
            L"■ 압축 파일 썸네일\r\n"
            L"  ・압축 파일을 열면 먼저 안의 이미지가 오른쪽에 썸네일로 표시됩니다. 클릭하면 그 페이지를 표시합니다\r\n"
            L"  ・페이지를 보는 중에 「{kb.nav_up}」(Alt+↑)를 누르면 썸네일 목록으로 돌아갑니다\r\n"
            L"  ・휠을 누른 채 위아래로 굴리거나 Ctrl+휠로 썸네일 크기를 바꿀 수 있습니다\r\n"
            L"  ・뷰어 도구 모음의 버튼으로 「{settings.archivelist}」를 전환할 수 있습니다\r\n"
            L"\r\n"
            L"■ 마우스 제스처\r\n"
            L"  ・뷰어와 오른쪽 썸네일 목록 위에서 오른쪽 버튼을 누른 채 움직인 뒤 놓으면 조작할 수 있습니다\r\n"
            L"  ・← {kb.nav_back}　→ {kb.nav_forward}　↑ {kb.prev_archive}　↓ {kb.next_archive}　↑↓ {kb.nav_up}　↓← {kb.last_page}　↓→ {kb.first_page}\r\n"
            L"  ・그리는 도중에 Esc나 왼쪽 클릭을 누르면 취소됩니다\r\n"
            L"  ・설정의 「{settings.tab.gesture}」 탭에서 제스처를 바꾸거나 왼쪽 버튼으로도 그릴 수 있게 할 수 있습니다\r\n"},
        {L"help.text.view",
            L"■ 양면 보기\r\n"
            L"  ・자동 모드에서는 세로 이미지는 양면, 가로 이미지는 단독으로 표시합니다\r\n"
            L"  ・1키로 단일, 2키로 양면, 3키로 자동으로 전환합니다\r\n"
            L"  ・{kb.binding} (B): {kb.bind_ltr} / {kb.bind_rtl} 전환\r\n"
            L"\r\n"
            L"■ 확대/축소\r\n"
            L"  ・Ctrl을 누른 채 마우스 휠을 굴리면 부드럽게 확대/축소됩니다\r\n"
            L"  ・휠을 누른 채 굴려도 부드럽게 확대/축소할 수 있습니다\r\n"
            L"  ・Ctrl+0으로 배율을 100%로 되돌립니다. 실제 크기로 보려면 「{kb.original}」를 사용합니다\r\n"
            L"  ・배율 오른쪽의 자물쇠 버튼으로 「{settings.keepzoom}」를 전환합니다 (배율을 오른쪽 클릭해도 같음)\r\n"
            L"\r\n"
            L"■ 회전\r\n"
            L"  ・툴바의 회전 버튼 또는 Ctrl+R로 이미지를 회전합니다\r\n"
            L"  ・같은 책이나 폴더 안에서는 페이지를 넘겨도 회전이 유지됩니다 (설정의 「{settings.keeprotation}」에서 끌 수 있음). 두 페이지 표시 중에는 회전할 수 없습니다\r\n"
            L"\r\n"
            L"■ 전체 화면\r\n"
            L"  ・F11 키로 전체 화면을 전환합니다\r\n"
            L"  ・Esc 키로 일반 보기로 돌아갑니다\r\n"
            L"  ・{menu.simple_mode} (X): 바를 숨기고 사이드바만 남깁니다\r\n"
            L"  ・내비게이션 바 오른쪽의 아래쪽이 나뉜 창 모양 버튼으로 파일 목록만 숨기고 트리를 아래까지 넓힐 수 있습니다. 다시 누르면 돌아옵니다. 숨긴 동안에도 페이지는 그대로 넘길 수 있습니다\r\n"
            L"  ・그 옆의 위쪽이 나뉜 창 모양 버튼으로 뷰어 도구 모음만 숨길 수 있습니다. 다시 누르면 돌아옵니다\r\n"
            L"  ・더블 클릭으로도 전체 화면을 전환할 수 있습니다 (동작을 지정한 영역에서는 그 동작을 합니다. 기본값에서는 가운데에서만 전체 화면 전환)\r\n"
            L"\r\n"
            L"■ 바 표시\r\n"
            L"  ・설정의 「{settings.display}」에서 주소 표시줄과 상태 표시줄을 숨길 수 있습니다\r\n"
            L"  ・주소 표시줄(경로를 입력해 이동할 수 있는 칸)은 처음에는 숨겨져 있습니다. 보이려면 「{settings.showaddress}」를 켭니다\r\n"
            L"  ・같은 곳의 「{settings.autohidetoolbar}」를 켜면 커서를 오른쪽 화면 맨 위에 올렸을 때만 도구 모음이 나타나고, 이미지는 오른쪽 화면 전체에 표시됩니다\r\n"
            L"\r\n"
            L"■ 페이지 게이지\r\n"
            L"  ・커서를 뷰어 아래쪽으로 가져가면 게이지가 나타납니다. 클릭하거나 드래그하면 그 페이지로 이동하며, 페이지의 작은 그림과 번호가 표시됩니다\r\n"
            L"  ・설정의 「{settings.display}」에서 「{settings.pagegauge}」로 끌 수 있습니다\r\n"
            L"  ・「{settings.pagegaugealways}」를 켜면 뷰어 아래에 가는 게이지와 페이지 번호가 항상 표시됩니다. 이미지는 그 위쪽에 맞춰져 겹치지 않습니다. 동영상이거나 이미지가 한 장뿐일 때는 표시되지 않습니다\r\n"
            L"\r\n"
            L"■ 커서 숨기기\r\n"
            L"  ・이미지 위에서 마우스를 3초 동안 움직이지 않으면 커서와 그 자리의 조작 표시가 사라집니다. 움직이면 다시 나타납니다. 숨겨진 동안에도 클릭과 휠은 그대로 쓸 수 있습니다\r\n"
            L"  ・설정의 「{settings.display}」에서 「{settings.hidecursor}」로 끌 수 있습니다\r\n"
            L"\r\n"
            L"■ 터치 조작\r\n"
            L"  ・핀치로 확대·축소, 옆으로 밀어 이전/다음 페이지, 확대 중에는 드래그로 이미지를 이동합니다\r\n"
            L"\r\n"
            L"■ 자동 페이지 넘기기\r\n"
            L"  ・뷰어 도구 모음의 재생 버튼이나 A 키로 시작・정지합니다. 버튼을 오른쪽 클릭하면 간격(1〜60초)을 고를 수 있습니다\r\n"
            L"  ・메뉴에서 「셔플」을 켜면 지금의 폴더·압축 파일 안에서 무작위로 골라 표시합니다(같은 이미지가 이어질 수도 있으며 멈추지 않습니다). 직접 넘길 때는 보통 순서입니다\r\n"
            L"  ・직접 페이지를 넘겨도 계속되며 대기 시간은 처음부터 다시 셉니다. 책의 끝에서는 「{settings.wrap}」를 따릅니다 (꺼져 있으면 멈춤)\r\n"
            L"  ・동영상・음성 페이지와 썸네일 목록을 표시하는 동안에는 넘기지 않고 기다립니다\r\n"
            L"\r\n"
            L"■ {corr.title}\r\n"
            L"  ・E 키 또는 설정의 「{settings.display}」에 있는 「{corr.title}」의 「{settings.correction.open}」로 창을 엽니다. 연 채로 페이지를 넘길 수 있고, 값을 바꾸면 바로 보입니다. 원본 파일은 바뀌지 않습니다\r\n"
            L"  ・「{corr.preset}」에서 가까운 것을 고르고 슬라이더로 맞춥니다. 슬라이더를 오른쪽 클릭하면 그 항목만 처음 값으로 돌아갑니다. 「{corr.save}」로 내 설정을 남길 수 있습니다\r\n"
            L"  ・Shift+E로 켜고 끕니다. 「{corr.own}」를 선택하면 그 책의 값만 따로 기억합니다\r\n"
            L"  ・도구 모음 버튼은 처음에는 숨겨져 있습니다(도구 모음 편집에서 표시). 동영상과 섬네일에는 적용되지 않습니다\r\n"
            L"\r\n"
            L"■ {settings.aiupscale}\r\n"
            L"  ・사용하는 AI는 'waifu2x'입니다. 많은 일러스트를 학습한 AI로, 이미지를 가로세로 2배로 다시 그려 흐린 선과 글자를 또렷하게 하고 JPEG 노이즈를 없앱니다. 만화와 일러스트용이며, 사진에서는 세밀한 질감이 사라질 수 있습니다\r\n"
            L"  ・원래 크기보다 크게 표시한 이미지에만 적용됩니다. 작은 이미지는 「{settings.enlarge}」를 켜거나 확대하세요. 화면보다 큰 이미지는 줄여서 표시하므로 바뀌지 않습니다\r\n"
            L"  ・먼저 평소 이미지를 표시하고, 완성되면 바꿉니다. 이 PC의 GPU로 처리하며 인터넷으로 보내지 않습니다. Vulkan을 지원하는 GPU가 필요합니다. 원본 파일은 바뀌지 않습니다\r\n"
            L"  ・PDF, 동영상, 움직이는 이미지, 투명한 부분이 있는 이미지, 약 420만 화소를 넘는 이미지에는 적용되지 않습니다. 설정의 「{settings.tab.shortcuts}」에서 키를 지정하면 켜고 끈 모습을 비교할 수 있습니다\r\n"
            L"\r\n"
            L"■ 뷰어 분리/되돌리기\r\n"
            L"  ・뷰어 도구 모음 오른쪽 끝의 버튼으로 뷰어를 별도 창으로 분리할 수 있습니다. 그 창을 닫으면 원래대로 돌아갑니다. 분리한 창에서는 커서를 맨 위로 가져갈 때만 도구 모음이 나타납니다. 설정의 「{settings.display}」에서 「{settings.detachedtoolbar}」를 켜면 항상 표시됩니다(동영상과 전체 화면 제외)\r\n"},
        {L"help.text.tree",
            L"■ 네 가지 모드\r\n"
            L"  ・일반 모드: 즐겨찾기, 자주 사용하는 폴더, 드라이브를 표시합니다\r\n"
            L"  ・서재 모드: 등록한 압축 파일과 폴더만 표시합니다\r\n"
            L"    서재를 만들어 정리할 수 있습니다\r\n"
            L"  ・기록 모드: 이전에 열었던 압축 파일, 동영상, 오디오를 최신 순으로 나열합니다\r\n"
            L"  ・★ 모드: 별점을 매긴 항목이 별 개수별로 표시됩니다\r\n"
            L"  ・심플 모드에서는 트리 위의 작은 버튼으로 전환·설정을 할 수 있고, 뷰어 도구 모음도 표시할 수 있습니다\r\n"
            L"  ・심플 모드에서 사이드바를 숨기면 위쪽의 작은 버튼 줄도 숨길 수 있습니다(설정). 창 맨 위로 커서를 가져가면 나타납니다\r\n"
            L"  ・⤒ {ui.treetop}　○ {ui.treereveal}　⤓ {ui.treebottom}\r\n"
            L"\r\n"
            L"■ 즐겨찾기\r\n"
            L"  ・폴더나 압축 파일을 오른쪽 클릭하여 「{ctx.addfav}」를 선택합니다\r\n"
            L"  ・해제하려면 오른쪽 클릭하여 「{ctx.removefav}」를 선택합니다 (파일은 삭제되지 않습니다)\r\n"
            L"\r\n"
            L"■ 서재\r\n"
            L"  ・오른쪽 클릭하여 「{ctx.addshelf}」를 선택하면 원하는 서재에 등록합니다\r\n"
            L"  ・폴더를 오른쪽 클릭하고 「{ctx.shelfascat}」를 선택하면\r\n"
            L"    안의 폴더, 압축 파일, 이미지를 한꺼번에 등록합니다\r\n"
            L"  ・이렇게 만든 책장은 원래 폴더를 따라갑니다. 내용이 바뀌면 다음에 책장을 표시할 때 맞춰집니다\r\n"
            L"\r\n"
            L"■ 5단계 별점\r\n"
            L"  ・뷰어 도구 모음의 별 5개에 커서를 올리고 클릭하면 보고 있는 책이나 이미지에 ★1~5를 매길 수 있습니다. 같은 개수를 다시 누르면 지워집니다 (Ctrl+1~5, 오른쪽 클릭 → 「{ctx.rate}」도 같습니다)\r\n"
            L"  ・탐색 모음의 ★ 버튼을 누르면 ★ 화면이 나타나고, 서재와 같은 형태로 별 개수별 책장이 표시됩니다. 항목을 클릭하면 원래 위치에서 엽니다. 압축 파일과 PDF는 압축 파일 전체에 매겨집니다\r\n"
            L"  ・설정의 「{settings.display}」에서 「{settings.starrating}」으로 끌 수 있습니다. 꺼도 별점은 남습니다\r\n"
            L"\r\n"
            L"■ NAS와 다른 PC(네트워크)\r\n"
            L"  ・트리의 드라이브 아래에 있는 「{tree.network}」를 펼치면 같은 네트워크의 NAS와 PC가 표시됩니다(모두 찾는 데 30초 정도 걸릴 수 있습니다)\r\n"
            L"  ・표시되지 않으면 「{net.add}」를 누르고 NAS 이름이나 IP 주소를 입력합니다. 제거하려면 오른쪽 클릭→「{net.remove}」를 선택합니다\r\n"
            L"  ・비밀번호가 필요하면 Windows 화면이 나타납니다. karikari 설정에는 저장되지 않습니다\r\n"
            L"  ・「{net.offline}」라고 표시되면 접었다가 다시 펼치면 다시 연결합니다\r\n"
            L"\r\n"
            L"■ 트리 필터\r\n"
            L"  ・제목 줄의 입력란에 글자를 입력하면 이름에 그 글자가 들어간 항목만 남습니다\r\n"
            L"  ・일반 모드: 열려 있는 폴더 안에서 찾습니다 (닫힌 폴더 안은 찾지 않습니다)\r\n"
            L"  ・서재 모드: 등록한 모든 서재와 그 안의 책에서 찾습니다\r\n"
            L"  ・일치하는 항목은 굵게 표시됩니다. 입력란을 비우면 원래대로 돌아갑니다\r\n"
            L"  ・모드를 바꾸면 입력란이 비워집니다\r\n"},
        {L"help.text.file",
            L"■ 파일 목록 표시\r\n"
            L"  ・상단의 버튼으로 목록 보기와 그리드(썸네일) 보기를 전환합니다\r\n"
            L"  ・그리드 보기 위에서 Ctrl+휠, 또는 휠을 누른 채 돌리면 썸네일 크기를 바꿀 수 있습니다\r\n"
            L"  ・{nav.hover} (P): 이미지나 압축 파일에 마우스를 올리면 미리보기를 표시합니다\r\n"
            L"\r\n"
            L"■ 이름 바꾸기\r\n"
            L"  ・파일이나 폴더를 선택하고 F2를 누르면 이름을 바로 편집할 수 있습니다\r\n"
            L"\r\n"
            L"■ 파일 삭제\r\n"
            L"  ・Delete 키 또는 오른쪽 클릭 메뉴로 삭제합니다\r\n"
            L"  ・삭제된 파일은 휴지통으로 이동합니다. 휴지통을 쓸 수 없는 곳(네트워크 등)에서는\r\n"
            L"    완전히 삭제할지 확인합니다\r\n"
            L"\r\n"
            L"■ 파일 필터링\r\n"
            L"  ・파일 목록 위의 입력란에 문자를 입력하면\r\n"
            L"    이름이 일치하는 파일만 표시됩니다\r\n"
            L"\r\n"
            L"■ 하위 폴더까지 검색 (깊은 필터)\r\n"
            L"  ・트리 필터 칸 오른쪽의 돋보기 버튼(Ctrl+Shift+F)을 누르면 필터 칸이 깊이 검색합니다. 다시 누르면 원래대로 돌아갑니다\r\n"
            L"  ・칸에 이름의 일부를 넣고 Enter를 누르면 트리에서 선택한 폴더 아래를 모두 돕니다 (압축 파일 안은 찾지 않습니다)\r\n"
            L"  ・트리는 그 폴더까지의 경로와, 이름이 일치한 폴더·압축 파일·이미지·동영상만 남습니다. 일치한 항목은 굵게 표시됩니다\r\n"
            L"  ・행을 누르면 일반 트리처럼 열립니다 (이미지는 그 폴더를 열고 그 이미지를 표시합니다)\r\n"
            L"  ・폴더를 오른쪽 클릭해 「이 폴더에서 검색…」을 골라도 그 폴더에서 찾을 수 있습니다\r\n"
            L"  ・공백으로 나눈 단어는 모두 포함해야 합니다. Esc로 중지, 칸을 비우면 원래 트리로 돌아갑니다\r\n"},
        {L"help.text.settings",
            L"  ・언어와 테마({settings.theme.light} / {settings.theme.dark})는 선택하면 바로 바뀌고\r\n"
            L"    「{settings.ok}」을 누르면 저장됩니다\r\n"
            L"  ・다른 설정은 「{settings.ok}」을 누르면 반영됩니다\r\n"
            L"\r\n"
            L"■ 키보드 단축키 변경\r\n"
            L"  ・설정 화면의 「{settings.tab.shortcuts}」 탭에서 모든 작업의 키를 변경할 수 있습니다\r\n"
            L"  ・하나의 작업에 여러 키를 등록할 수 있습니다\r\n"
            L"  ・마우스 버튼, 휠, F13-F24, 미디어 키도 할당할 수 있습니다\r\n"
            L"\r\n"
            L"■ 마우스 제스처 변경\r\n"
            L"  ・「{settings.tab.gesture}」 탭에서 제스처를 추가, 변경, 삭제할 수 있습니다. 직접 그리거나 화살표 버튼으로 입력합니다\r\n"
            L"  ・사용할 버튼(오른쪽/왼쪽), 궤적 표시 여부와 그 색도 선택할 수 있습니다\r\n"
            L"  ・오른쪽 화면(뷰어와 목록)의 오른쪽 클릭 메뉴는 기본적으로 표시되지 않습니다. 이 탭에서 켤 수 있습니다\r\n"
            L"\r\n"
            L"■ 도구 모음 버튼 선택과 순서 바꾸기\r\n"
            L"  ・「{settings.display}」 탭의 「{settings.toolbarbuttons}」에서 「{toolbar.edit}」을 누르면 설정을 저장하고 닫은 뒤 편집이 시작됩니다\r\n"
            L"  ・버튼은 끌어서 옮길 수 있습니다. 도구 모음을 오른쪽 클릭하면 표시하거나 숨길 수 있습니다(「{toolbar.reset}」도 여기에 있습니다)\r\n"
            L"  ・끝나면 「{toolbar.done}」 또는 Esc 키를 누릅니다\r\n"},
    };
}

static void LoadEs()
{
    g_strings = {
        {L"tree.desktop",    L"Escritorio"},
        {L"tree.downloads",  L"Descargas"},
        {L"tree.documents",  L"Documentos"},
        {L"tree.pictures",   L"Imágenes"},
        {L"tree.videos",     L"Vídeos"},
        {L"tree.music",      L"Música"},
        {L"tree.localdisk",  L"Disco local"},
        {L"tree.network", L"Red"},
        {L"net.searching", L"Buscando…"},
        {L"net.none", L"No se encontró nada"},
        {L"net.add", L"Añadir NAS o carpeta compartida…"},
        {L"net.rescan", L"Buscar de nuevo"},
        {L"net.remove", L"Quitar de la lista"},
        {L"net.addtitle", L"Añadir NAS o carpeta compartida"},
        {L"net.prompt", L"Nombre o IP del NAS (p. ej. 192.168.1.10)"},
        {L"net.badname", L"No se puede usar este nombre"},
        {L"net.offline", L"No se puede conectar"},
        {L"net.denied", L"Acceso denegado"},
        {L"list.name",       L"Nombre"},
        {L"list.size",       L"Tamaño"},
        {L"list.type",       L"Tipo"},
        {L"list.date",       L"Fecha de modificación"},
        {L"list.filter",     L"Filtro"},
        {L"type.folder",     L"Carpeta"},
        {L"type.file",       L"Archivo"},
        {L"type.jpeg",       L"Imagen JPEG"},
        {L"type.png",        L"Imagen PNG"},
        {L"type.svg",        L"Imagen SVG"},
        {L"type.psd",        L"Imagen PSD"},
        {L"type.gif",        L"Imagen GIF"},
        {L"type.bmp",        L"Imagen BMP"},
        {L"type.webp",       L"Imagen WebP"},
        {L"type.avif",       L"Imagen AVIF"},
        {L"type.tiff",       L"Imagen TIFF"},
        {L"type.ico",        L"Icono"},
        {L"type.zip",        L"Archivo ZIP"},
        {L"type.7z",         L"Archivo 7z"},
        {L"type.rar",        L"Archivo RAR"},
        {L"type.lzh",        L"Archivo LZH"},
        {L"type.pdf",        L"Documento PDF"},
        {L"type.epub",       L"Libro electrónico EPUB"},
        {L"ctx.fullscreen",      L"Pantalla completa"},
        {L"ctx.copyimage",       L"Copiar imagen"},
        {L"ctx.copypath",        L"Copiar ruta"},
        {L"ctx.copyparentpath",  L"Copiar ruta de carpeta superior"},
        {L"ctx.openassoc",       L"Abrir con app predeterminada"},
        {L"ctx.explorer",        L"Mostrar en Explorador"},
        {L"ctx.addfav",          L"Agregar a favoritos"},
        {L"ctx.removefav",       L"Quitar de favoritos"},
        {L"ctx.removehistory",   L"Quitar del historial"},
        {L"ui.stars",          L"Destacados"},
        {L"settings.toolbarbuttons", L"Cambiar los botones de la parte superior"},
        {L"toolbar.edit", L"Cambiar..."},
        {L"corr.title", L"Corrección de imagen"},
        {L"corr.on", L"Aplicar corrección"},
        {L"corr.own", L"Usar ajustes propios para este libro"},
        {L"corr.preset", L"Preajuste"},
        {L"corr.preset.custom", L"(Manual)"},
        {L"corr.preset.none", L"Sin corrección"},
        {L"corr.preset.line", L"Realzar líneas tenues"},
        {L"corr.preset.yellow", L"Libro amarillento"},
        {L"corr.preset.dark", L"Escaneo oscuro"},
        {L"corr.preset.night", L"Lectura nocturna"},
        {L"corr.save", L"Guardar..."},
        {L"corr.savename", L"Nombre del preajuste"},
        {L"corr.delete", L"Eliminar"},
        {L"corr.tab.basic", L"Básico"},
        {L"corr.tab.color", L"Color"},
        {L"corr.tab.tone", L"Tono"},
        {L"corr.tab.edge", L"Bordes"},
        {L"corr.auto", L"Automático"},
        {L"corr.brightness", L"Brillo"},
        {L"corr.contrast", L"Contraste"},
        {L"corr.sharpen", L"Enfoque"},
        {L"corr.gray", L"Blanco y negro"},
        {L"corr.tone", L"Color"},
        {L"corr.tone.color", L"Original"},
        {L"corr.tone.gray", L"Blanco y negro"},
        {L"corr.tone.sepia", L"Sepia"},
        {L"corr.paper", L"Quitar amarillo"},
        {L"corr.temperature", L"Temperatura"},
        {L"corr.saturation", L"Saturación"},
        {L"corr.invert", L"Invertir claro y oscuro"},
        {L"corr.gamma", L"Gamma"},
        {L"corr.inblack", L"Negro de entrada"},
        {L"corr.inwhite", L"Blanco de entrada"},
        {L"corr.outblack", L"Negro de salida"},
        {L"corr.outwhite", L"Blanco de salida"},
        {L"corr.curve", L"Curva de tonos"},
        {L"corr.ch.all", L"Todo"},
        {L"corr.ch.red", L"Rojo"},
        {L"corr.ch.green", L"Verde"},
        {L"corr.ch.blue", L"Azul"},
        {L"corr.curvereset", L"Restablecer curva"},
        {L"corr.curvenote", L"Haz clic en la línea para añadir un punto y arrástralo para moverlo. Clic derecho en un punto para quitarlo. La forma gris muestra la distribución de brillo de la página actual"},
        {L"corr.radius", L"Radio"},
        {L"corr.threshold", L"Umbral"},
        {L"corr.blur", L"Desenfoque"},
        {L"corr.compare", L"Mantener para ver el original"},
        {L"corr.reset", L"Restablecer"},
        {L"corr.close", L"Cerrar"},
        {L"settings.correction.open", L"Abrir..."},
        {L"kb.correction", L"Ventana de corrección de imagen"},
        {L"kb.correction_toggle", L"Activar/desactivar corrección de imagen"},
        {L"settings.toolbarbuttons.note", L"Oculta los botones que no usas o cambia su orden. Esta ventana se cierra (los cambios se guardan) y las instrucciones aparecen en pantalla"},
        {L"settings.correction.note", L"Hace más legibles las líneas tenues, las páginas amarillentas y los escaneos oscuros. Los archivos originales no cambian"},
        {L"toolbar.help.title", L"Editando los botones de las barras"},
        {L"toolbar.help", L"• Mover: arrastra un botón con el botón izquierdo (a cualquiera de los lados)\n• Ocultar / mostrar: clic derecho en la barra y cambia las marcas\n• Volver al inicio: «Restaurar botones predeterminados» en el menú del clic derecho\n\nAl terminar, pulsa el botón de abajo o la tecla Esc"},
        {L"toolbar.done", L"Terminar edición"},
        {L"toolbar.zoomnumber", L"Porcentaje de zoom"},
        {L"toolbar.pagenumber", L"Número de página"},
        {L"toolbar.reset", L"Restaurar botones predeterminados"},
        {L"toolbar.arrangetip", L"Arrastra para reordenar, clic derecho para mostrar u ocultar (Esc para terminar)"},
        {L"viewer.detach",     L"Separar el visor en su propia ventana"},
        {L"viewer.attach",     L"Devolver el visor a la ventana principal"},
        {L"ctx.removestar",    L"Quitar destacado"},
        {L"stars.unrated", L"Sin puntuar"},
        {L"ctx.rate", L"Puntuar"},
        {L"ctx.rateclear", L"Quitar puntuación"},
        {L"status.ratingRemoved", L"Puntuación quitada"},
        {L"stars.empty",       L"Aún no hay nada (puntúa con las estrellas sobre el visor)"},
        {L"history.empty",     L"Aún no hay historial"},
        {L"dlg.starsclear",    L"¿Quitar todos los destacados?"},
        {L"ctx.removemissingstars", L"Quitar destacados no encontrados (%d)"},
        {L"dlg.removemissingstars", L"¿Quitar %d destacados cuyos archivos no se encuentran?"},
        {L"shelf.empty",         L"Esta estantería aún no tiene libros"},
        {L"shelf.books",         L"%d libros"},
        {L"folder.empty",        L"Esta carpeta está vacía"},
        {L"shelf.none",          L"Aún no hay estanterías"},
        {L"ctx.rename",          L"Cambiar nombre"},
        {L"ctx.delete",          L"Eliminar"},
        {L"ctx.properties",      L"Propiedades"},
        {L"open.media", L"Imágenes, comprimidos, vídeo y audio"},
        {L"open.all", L"Todos los archivos"},
        {L"dlg.confirm",    L"Confirmar"},
        {L"dlg.delete",     L"¿Eliminar \"%s\"?"},
        {L"dlg.settings",   L"Configuración"},
        {L"status.cantplay",     L"No se puede reproducir (coloque libmpv-2.dll)"},
        {L"status.cantopen",     L"No se puede abrir el archivo (7z.dll no encontrado)"},
        {L"notice.extract",      L"Extraiga todo el archivo zip antes de ejecutar karikari.\n\nSi se ejecuta desde dentro del zip, no se pueden cargar los archivos necesarios, no se pueden abrir archivos comprimidos ni vídeos y la configuración no se conserva."},
        {L"notice.missing",      L"No se pudo cargar un archivo necesario y no se pueden abrir archivos comprimidos.\nColóquelo en la misma carpeta que karikari.exe."},
        {L"status.loading",      L"Cargando..."},
        {L"status.loadfailed", L"No se puede cargar la imagen (dañada o no compatible)"},
        {L"status.encrypted", L"No se admiten archivos con contraseña"},
        {L"status.nofiles", L"No hay archivos que mostrar"},
        {L"status.notfound", L"No se encuentra el archivo"},
        {L"viewer.zone.prevpage", L"Página anterior"},
        {L"viewer.zone.nextpage", L"Página siguiente"},
        {L"viewer.zone.prevbook", L"Archivo anterior"},
        {L"viewer.zone.nextbook", L"Archivo siguiente"},
        {L"viewer.zone.prevfolder", L"Carpeta anterior"},
        {L"viewer.zone.nextfolder", L"Carpeta siguiente"},
        {L"status.nospace", L"No hay espacio en disco para abrir el archivo interior"},
        {L"nav.history",    L"Historial"},
        {L"nav.favorites",  L"Favoritos"},
        {L"ui.folder",      L"Carpeta"},
        {L"ui.treetop",     L"Ir al principio"},
        {L"ui.treebottom",  L"Ir al final"},
        {L"ui.treereveal",  L"Mostrar ubicación actual"},
        {L"ui.address",     L" Dirección(A)"},
        {L"ui.bookshelf",   L"Estantería"},
        {L"ui.history",     L"Historial"},
        {L"ui.settings",    L"Configuración"},
        {L"ui.help",        L"Ayuda"},
        {L"nav.back",       L"Atrás"},
        {L"nav.forward",    L"Adelante"},
        {L"nav.up",         L"Arriba"},
        {L"nav.simple_viewertb", L"Mostrar barra del visor (modo simple)"},
        {L"nav.refresh",    L"Actualizar"},
        {L"nav.list",       L"Vista de lista"},
        {L"nav.grid",       L"Vista de cuadrícula"},
        {L"nav.hover",      L"Vista previa"},
        {L"nav.toggle_bars", L"Ocultar barras"},
        {L"nav.toggle_sidebar", L"Ocultar barra lateral"},
        {L"nav.toggle_viewertb", L"Ocultar la barra del visor"},
        {L"nav.toggle_navbar", L"Ocultar barra de navegación"},
        {L"nav.toggle_addressbar", L"Mostrar/ocultar barra de direcciones"},
        {L"menu.open",        L"Abrir..."},
        {L"menu.open_folder", L"Abrir carpeta..."},
        {L"menu.simple_mode", L"Modo simple"},
        {L"kb.fit_window",  L"Ajustar a ventana"},
        {L"kb.fit_width",   L"Ajustar al ancho"},
        {L"kb.fit_height",  L"Ajustar al alto"},
        {L"kb.original",    L"Tamaño original"},
        {L"kb.zoom_in",     L"Ampliar"},
        {L"kb.zoom_out",    L"Reducir"},
        {L"kb.view_auto",   L"Automático"},
        {L"kb.view_single", L"Página única"},
        {L"kb.view_spread", L"Doble página"},
        {L"kb.binding",     L"Dirección de encuadernación"},
        {L"kb.rotate",      L"Girar a la derecha"},
        {L"kb.prev_page",      L"Página anterior"},
        {L"kb.next_page",      L"Página siguiente"},
        {L"kb.first_page",     L"Primera página"},
        {L"kb.last_page",      L"Última página"},
        {L"kb.prev_archive",   L"Archivo anterior"},
        {L"kb.next_archive",   L"Archivo siguiente"},
        {L"kb.nav_back",       L"Atrás"},
        {L"kb.nav_forward",    L"Adelante"},
        {L"kb.nav_up",         L"Carpeta principal"},
        {L"kb.open_item",      L"Abrir/Expandir"},
        {L"kb.fullscreen",     L"Pantalla completa"},
        {L"kb.zoom_reset",     L"Restablecer zoom"},
        {L"kb.copy_image",     L"Copiar imagen"},
        {L"kb.rotate_ccw",     L"Girar a la izquierda"},
        {L"kb.rename",         L"Renombrar"},
        {L"kb.delete_file",    L"Eliminar archivo"},
        {L"kb.play_pause",     L"Reproducir/Pausa"},
        {L"kb.refresh",        L"Actualizar"},
        {L"kb.help",           L"Ayuda"},
        {L"kb.escape",         L"Salir de pantalla completa"},
        {L"kb.bookshelf",      L"Alternar estantería"},
        {L"kb.history",        L"Alternar historial"},
        {L"kb.stars",         L"Alternar destacados"},
        {L"kb.keep_zoom",     L"Mantener zoom"},
        {L"kb.simple_viewer_toolbar", L"Mostrar barra del visor (modo simple)"},
        {L"kb.list_view",      L"Vista de lista"},
        {L"kb.grid_view",      L"Vista de cuadrícula"},
        {L"kb.hover_preview",  L"Vista previa"},
        {L"kb.settings",       L"Configuración"},
        {L"kb.view_cycle",     L"Cambiar modo de vista"},
        {L"kb.image_only",    L"Solo imagen (modo simple + ocultar barra lateral)"},
        {L"kb.page_list",     L"Lista de miniaturas"},
        {L"kb.search",     L"Filtro profundo"},
        {L"ui.search",     L"Filtro profundo (buscar en subcarpetas)"},
        {L"search.cue",     L"Buscar bajo «%s»…"},
        {L"search.running",     L"Buscando…"},
        {L"search.count",     L"%d encontrados"},
        {L"search.limit",     L"%d encontrados (límite)"},
        {L"ctx.searchhere",     L"Buscar en esta carpeta…"},
        {L"kb.slideshow",     L"Pasar página automáticamente"},
        {L"kb.detach_viewer",  L"Separar / devolver el visor"},
        {L"kb.rate_1", L"Puntuar con 1 estrella"},
        {L"kb.rate_2", L"Puntuar con 2 estrellas"},
        {L"kb.rate_3", L"Puntuar con 3 estrellas"},
        {L"kb.rate_4", L"Puntuar con 4 estrellas"},
        {L"kb.rate_5", L"Puntuar con 5 estrellas"},
        {L"kb.slideshow_shuffle",     L"Paso automático aleatorio"},
        {L"slideshow.shuffle",     L"Aleatorio"},
        {L"slideshow.interval",     L"Intervalo del paso automático"},
        {L"slideshow.seconds",     L"%d segundos"},
        {L"slideshow.second1",     L"%d segundo"},
        {L"slideshow.tip",     L"Clic derecho para elegir el intervalo"},
        {L"kb.bind_ltr",       L"Encuadernación izquierda"},
        {L"kb.bind_rtl",       L"Encuadernación derecha"},
        {L"ctx.addshelf",       L"Agregar a estantería"},
        {L"ctx.removeshelf",    L"Quitar de estantería"},
        {L"ctx.newshelf",       L"Crear nueva estantería..."},
        {L"ctx.shelfascat",     L"Agregar carpeta como estantería"},
        {L"ctx.shelfname",      L"Crear nueva estantería"},
        {L"ctx.shelfprompt",    L"Ingrese el nombre de la estantería:"},
        {L"ctx.deleteshelf",    L"Eliminar esta estantería"},
        {L"sort.asc",           L"Ascendente"},
        {L"sort.desc",          L"Descendente"},
        {L"ui.clearall",        L"Borrar todo"},
        {L"ui.renamethis",      L"Cambiar nombre"},
        {L"ui.filter",          L"Filtro..."},
        {L"edit.undo", L"Deshacer"},
        {L"edit.cut", L"Cortar"},
        {L"edit.copy", L"Copiar"},
        {L"edit.paste", L"Pegar"},
        {L"edit.delete", L"Eliminar"},
        {L"edit.selectall", L"Seleccionar todo"},
        {L"drive.network",      L"Unidad de red"},
        {L"drive.removable",    L"Disco extraíble"},
        {L"drive.cdrom",        L"Unidad CD/DVD"},
        {L"drive.local",        L"Disco local"},
        {L"media.repeat.off",   L"Repetición: no"},
        {L"media.repeat.one",   L"Repetición: este archivo"},
        {L"media.repeat.next",  L"Repetición: seguir con el siguiente vídeo o audio"},
        {L"media.autoplay",     L"Reproducción automática"},
        {L"media.speed",        L"Velocidad de reproducción"},
        {L"media.volume",       L"Volumen"},
        {L"dlg.bookshelfclear", L"¿Eliminar todos los registros de la estantería?"},
        {L"dlg.shelfdelete", L"¿Eliminar esta estantería? (Los archivos no se eliminan.)"},
        {L"dlg.historyclear",   L"¿Borrar todo el historial?"},
        {L"group.today",        L"Hoy"},
        {L"group.yesterday",    L"Ayer"},
        {L"group.thisweek",     L"Esta semana"},
        {L"group.lastweek",     L"Semana pasada"},
        {L"group.older",        L"Anterior"},
        // Diálogo de configuración
        {L"settings.tab.general",   L"General"},
        {L"settings.tab.shortcuts", L"Atajos"},
        {L"settings.nav",           L"Navegación"},
        {L"settings.wrap",          L"Repetir en los extremos"},
        {L"settings.spreadfirst",   L"Mostrar primera página sola en doble página"},
        {L"settings.spreadfirst.note", L"En la vista de dos páginas, solo la primera página (la portada) se muestra sola"},
        {L"settings.reversepage",   L"Usar la derecha para la página siguiente (botones de página y clics izquierda/derecha en pantalla)"},
        {L"settings.clickzones",    L"Usar clics sobre la imagen"},
        {L"settings.zonemore", L"Más zonas (20 alrededor de los bordes)"},
        {L"settings.gesture",      L"Usar gestos del ratón"},
        {L"settings.gesturetrail", L"Mostrar el trazo del gesto"},
        {L"settings.gesturecolor", L"Color del trazo"},
        {L"settings.gesturecolor.orange", L"Naranja"},
        {L"settings.gesturecolor.green", L"Verde"},
        {L"settings.gesturecolor.cyan", L"Cian"},
        {L"settings.gesturecolor.red", L"Rojo"},
        {L"settings.gesturecolor.yellow", L"Amarillo"},
        {L"settings.gesturecolor.system", L"Color de énfasis de Windows"},
        {L"settings.viewermenu", L"Mostrar el menú contextual en el panel derecho (visor y lista)"},
        {L"settings.gesturebutton", L"Botón del gesto"},
        {L"settings.gesturebutton.right", L"Botón derecho"},
        {L"settings.gesturebutton.left", L"Botón izquierdo (solo visor)"},
        {L"settings.gesturebutton.both", L"Derecho e izquierdo (izquierdo solo en visor)"},
        {L"settings.tab.gesture", L"Gestos del ratón"},
        {L"settings.tab.click", L"Clics en pantalla"},
        {L"settings.zone.none", L"Ninguno"},
        {L"settings.zone.help", L"La imagen se divide en zonas; elija la acción del clic izquierdo para cada zona que no sea el centro. En el centro, el doble clic alterna la pantalla completa y arrastrar mueve la imagen."},
        {L"settings.zone.edge", L"Tamaño de las zonas de clic (%). Un valor menor estrecha las zonas izquierda/derecha y superior/inferior y agranda el centro, que no hace nada"},
        {L"settings.zone.prevbook", L"Archivo comprimido / carpeta anterior"},
        {L"settings.zone.nextbook", L"Archivo comprimido / carpeta siguiente"},
        {L"settings.gesture.add", L"Añadir"},
        {L"settings.gesture.edit", L"Editar"},
        {L"settings.gesture.remove", L"Quitar"},
        {L"settings.gesture.reset", L"Restablecer gestos"},
        {L"settings.gesture.draw", L"Dibuje aquí arrastrando con un botón del ratón"},
        {L"settings.gesture.clear", L"Borrar"},
        {L"settings.gesture.title", L"Editar gesto"},
        {L"settings.gesture.limit", L"Hasta 4 trazos. No se puede repetir la misma dirección seguida"},
        {L"settings.fileload",      L"Carga de archivos"},
        {L"settings.recursive",     L"Mostrar imágenes de subcarpetas"},
        {L"settings.recursive.note", L"Al abrir una carpeta, las imágenes de sus subcarpetas también se muestran en la lista"},
        {L"settings.media",         L"Medios"},
        {L"settings.autoplay",      L"Reproducción automática"},
        {L"settings.perf",          L"Rendimiento"},
        {L"settings.memsection",    L"Memoria"},
        {L"settings.cache",         L"Límite de caché"},
        {L"settings.cache.note", L"Límite de memoria para guardar las imágenes precargadas. Cuanto mayor, más rápido al volver a páginas anteriores"},
        {L"settings.thumbdisksection", L"Miniaturas guardadas"},
        {L"settings.thumbdisk",     L"Guardar portadas de archivos y carpetas en disco (se verán más rápido)"},
        {L"settings.thumbdiskmb",   L"Límite (MB)"},
        {L"settings.thumbdiskused", L"En uso: %s"},
        {L"settings.thumbdiskclear",L"Eliminar miniaturas guardadas"},
        {L"settings.thumbdisknote",  L"Al superar el límite, se eliminan automáticamente las menos usadas recientemente."},
        {L"settings.thumbdiskclearconfirm", L"¿Eliminar todas las miniaturas guardadas (%s)?\n\nLas imágenes y los archivos originales no se eliminan.\nLas miniaturas se crean de nuevo la próxima vez que se muestren (tardará un poco más)."},
        {L"settings.display",       L"Visualización"},
        {L"settings.uisection", L"Interfaz"},
        {L"settings.enlarge",       L"Ampliar imágenes pequeñas al ajustar a la ventana"},
        {L"settings.archivelist",   L"Mostrar miniaturas al abrir un archivo comprimido"},
        {L"settings.keepzoom",      L"Mantener el zoom al cambiar de página (la siguiente se muestra desde el inicio de lectura)"},
        {L"settings.keeprotation",  L"Mantener la rotación dentro del mismo libro o carpeta"},
        {L"settings.theme", L"Tema"},
        {L"settings.theme.light", L"Claro"},
        {L"settings.theme.dark", L"Oscuro"},
        {L"settings.checkupdate", L"Buscar actualizaciones al iniciar"},
        {L"settings.language", L"Idioma"},
        {L"settings.updates", L"Actualizaciones"},
        {L"notice.openfail", L"No se pudo abrir el navegador. Abre esta página:"},
        {L"notice.copyurl", L"Copiar URL"},
        {L"settings.threshold",     L"Vertical hasta (ancho/alto)"},
        {L"settings.threshold.note", L"En la vista Automática, las páginas cuyo ancho ÷ alto sea igual o menor que este valor se consideran verticales y se muestran de dos en dos"},
        {L"settings.thumbsize",     L"Tamaño de miniatura"},
        {L"settings.thumbsize.note", L"Tamaño de las imágenes en la vista de cuadrícula (lista de miniaturas)"},
        {L"settings.previewsize",   L"Tamaño de vista previa"},
        {L"settings.previewsize.note", L"Con la vista previa activada en la barra de navegación, tamaño de la vista previa al dejar el cursor sobre una imagen o archivo comprimido en el árbol o las listas"},
        {L"settings.fontsize",      L"Tamaño de fuente"},
        {L"settings.fontsize.note", L"Tamaño del texto del lado izquierdo y de abajo: árbol, lista de archivos, historial, barra de estado, etc."},
        {L"settings.navbarscale",      L"Tamaño de los botones de la barra de navegación (%)"},
        {L"settings.navbarscale.note", L"Tamaño de los botones de la fila superior (atrás, adelante, estantería, ajustes, etc.). De 50 a 100; 100 es el tamaño original"},
        {L"settings.showaddress",   L"Mostrar barra de direcciones"},
        {L"settings.showstatus",    L"Mostrar barra de estado"},
        {L"settings.autohidetoolbar", L"Mostrar la barra del visor solo al pasar el cursor"},
        {L"settings.detachedtoolbar", L"Mostrar siempre la barra en la ventana separada"},
        {L"settings.hidefilelist", L"Ocultar solo la lista de archivos (ampliar el árbol)"},
        {L"settings.simplehidesidenav", L"En modo simple, ocultar también la fila de botones pequeños al ocultar la barra lateral"},
        {L"settings.simplehidesidenav.note", L"Lleva el cursor al borde superior de la ventana para mostrar la fila sobre la imagen"},
        {L"settings.pagegauge",       L"Mostrar una barra de páginas al llevar el cursor abajo del visor"},
        {L"settings.pagegaugealways", L"Mostrar siempre la barra de páginas (sin tapar la imagen)"},
        {L"settings.hidecursor",      L"Ocultar el cursor si el ratón no se mueve sobre la imagen"},
        {L"settings.aisection", L"IA"},
        {L"settings.aiupscale", L"Mejorar con IA las imágenes ampliadas"},
        {L"settings.aiupscale.note", L"«waifu2x», una IA de ampliación para manga e ilustraciones, redibuja la imagen al doble de tamaño con líneas y texto nítidos y elimina el ruido JPEG. Se ejecuta en la GPU de este PC y no envía imágenes a ningún sitio. Los archivos originales no cambian. Solo afecta a las imágenes mostradas a mayor tamaño que el original"},
        {L"status.ainotavailable", L"La mejora con IA no está disponible en este PC"},
        {L"settings.starrating", L"Usar puntuación con estrellas (1–5)"},
        {L"settings.starrating.note", L"Al activarlo, haz clic en las estrellas de la barra para puntuar libros e imágenes del 1 al 5. Lo puntuado se agrupa por estrellas en la pantalla ★"},
        {L"settings.action",        L"Acción"},
        {L"settings.key",           L"Tecla"},
        {L"settings.addkey",        L"Añadir entrada..."},
        {L"settings.removekey",     L"Quitar entrada"},
        {L"settings.resetkeys",     L"Restablecer atajos"},
        {L"settings.resetall",      L"Restablecer todo"},
        {L"settings.ok",            L"Aceptar"},
        {L"settings.cancel",        L"Cancelar"},
        {L"settings.resetconfirm",  L"¿Restablecer todas las configuraciones?"},
        {L"settings.keycapture",    L"Entrada de tecla"},
        {L"settings.keyprompt",     L"Pulse una tecla o botón del ratón, o gire la rueda.\n\nEl doble clic y Ctrl / Shift / Alt + clic\nizquierdo/derecho deben hacerse en esta ventana."},
        {L"input.left", L"Clic izquierdo"},
        {L"input.right", L"Clic derecho"},
        {L"input.middle", L"Botón central"},
        {L"input.x1", L"Botón atrás"},
        {L"input.x2", L"Botón adelante"},
        {L"input.wheel_up", L"Rueda arriba"},
        {L"input.wheel_down", L"Rueda abajo"},
        {L"input.tilt_left", L"Inclinar izquierda"},
        {L"input.tilt_right", L"Inclinar derecha"},
        {L"input.mid_wheel_up", L"Botón central + rueda arriba"},
        {L"input.mid_wheel_down", L"Botón central + rueda abajo"},
        {L"input.dblclick", L"Doble clic"},
        {L"input.gesture", L"Gesto"},
        {L"gesture.none", L"(ninguno)"},
        {L"settings.keyprompt.gesture", L"Arrastre con el botón derecho para asignar un gesto del ratón."},
        {L"kb.zoom_in_smooth", L"Ampliar suavemente"},
        {L"kb.zoom_out_smooth", L"Reducir suavemente"},
        {L"settings.keyconflict", L"Esta entrada ya está asignada a la acción anterior. ¿Reasignarla?"},
        // Diálogo de ayuda
        {L"help.title",         L"Ayuda - Cómo usar karikari"},
        {L"help.tab.basic",     L"Básico"},
        {L"help.tab.view",      L"Modo de vista"},
        {L"help.tab.tree",      L"Vista de árbol"},
        {L"help.tab.file",      L"Operaciones de archivo"},
        {L"help.tab.settings",  L"Configuración"},
        {L"help.tab.about",     L"Acerca de"},
        {L"help.version",       L"Versión 1.0.0"},
        {L"help.subtitle",      L"Visor de imágenes, vídeos y archivos"},
        {L"help.authorlabel",   L"Autor:"},
        {L"help.authorname",    L"shimao"},
        {L"help.desclabel",     L"Descripción:"},
        {L"help.desc1",         L"Explore archivos ZIP/RAR/7z directamente. Compatible con vista doble y reproducción de vídeo."},
        {L"help.desc2",         L""},
        {L"help.close",         L"Cerrar"},
        {L"help.checkupdate",    L"Buscar actualizaciones"},
        {L"help.update.checking", L"Comprobando..."},
        {L"help.update.latest",  L"Tienes la última versión"},
        {L"help.update.available", L"v%s disponible"},
        {L"update.popup", L"Hay una nueva versión %s disponible.\n¿Abrir la página de descarga?"},
        {L"help.update.error",   L"No se pudo comprobar"},
        {L"help.update.download", L"Descargar"},
        {L"help.text.basic",
            L"■ Ver imágenes\r\n"
            L"  ・Seleccione una carpeta o archivo comprimido desde el árbol o la lista de archivos a la izquierda\r\n"
            L"  ・Use las teclas ← → o la rueda del ratón para pasar páginas\r\n"
            L"  ・Presione Home / End para ir a la primera o última página\r\n"
            L"  ・«{settings.clickzones}» está activado de forma predeterminada (cámbielo con el botón del cursor en la barra del visor). La imagen se divide en 13 zonas, cada una con su acción\r\n"
            L"  ・Active «{settings.zonemore}» en la pestaña «{settings.tab.click}» para dividir las filas superior e inferior en 7 y las columnas izquierda y derecha en arriba / centro / abajo, con 20 zonas alrededor (las zonas nuevas empiezan como «{settings.zone.none}»). Las zonas nuevas que se dejan en «{settings.zone.none}» pasan a formar parte del botón central vecino\r\n"
            L"  ・«Tamaño de las zonas de clic» en la pestaña «{settings.tab.click}» estrecha a la vez las zonas izquierda/derecha y superior/inferior (de 5 a 25 %; 19 es el valor inicial; el dibujo de al lado muestra el tamaño)\r\n"
            L"  ・Predeterminado: izquierda/derecha pasan página (izquierda = siguiente), las esquinas superior izquierda/derecha llevan a la última/primera página, los centros superior/inferior cambian al archivo comprimido o carpeta anterior/siguiente, las zonas interiores superiores ejecutan «{kb.image_only}» y suben a la carpeta superior, y la fila inferior abre la estantería, el historial, la lista de miniaturas y las estrellas\r\n"
            L"  ・Al activar «{settings.reversepage}» se invierten izquierda y derecha para las páginas y para la primera/última página\r\n"
            L"  ・Puede cambiar la acción de cada zona que no sea el centro en la pestaña «{settings.tab.click}» de la configuración (el doble clic en el centro alterna la pantalla completa)\r\n"
            L"  ・Las teclas de esta ayuda son las predeterminadas. Cámbielas en la configuración, \"{settings.tab.shortcuts}\"\r\n"
            L"\r\n"
            L"■ Abrir archivos comprimidos\r\n"
            L"  ・Compatible con archivos ZIP, 7z, RAR, TAR (incluidos tar.gz y similares), CBZ, CBR, CB7, CBT y LZH\r\n"
            L"  ・Los PDF y los EPUB de imágenes se abren como un libro, igual que los archivos comprimidos\r\n"
            L"  ・Con un archivo comprimido abierto, use ↑ ↓ para ir al anterior o siguiente de la misma carpeta\r\n"
            L"  ・Al ver una carpeta en pantalla completa, ↑ ↓ pasa a la carpeta anterior o siguiente\r\n"
            L"\r\n"
            L"■ Reproducir vídeo y audio\r\n"
            L"  ・Presione Espacio para alternar reproducción/pausa\r\n"
            L"  ・Presione el botón \"A\" en la barra de reproducción para activar/desactivar la reproducción automática\r\n"
            L"  ・El botón de repetición de la barra de reproducción alterna entre no repetir, repetir este archivo y seguir con el siguiente vídeo o audio de la misma carpeta o archivo comprimido. Con «{settings.wrap}» activado, tras el último vuelve al primero\r\n"
            L"\r\n"
            L"■ Miniaturas del archivo\r\n"
            L"  ・Al abrir un archivo comprimido, sus imágenes aparecen primero como miniaturas a la derecha. Haga clic en una para mostrar esa página\r\n"
            L"  ・Mientras ve una página, pulse \"{kb.nav_up}\" (Alt+↑) para volver a las miniaturas\r\n"
            L"  ・Gire la rueda mientras la presiona, o use Ctrl+rueda, para cambiar el tamaño de las miniaturas\r\n"
            L"  ・Un botón de la barra del visor alterna \"{settings.archivelist}\"\r\n"
            L"\r\n"
            L"■ Gestos del ratón\r\n"
            L"  ・Sobre el visor y la lista de miniaturas de la derecha, mantenga pulsado el botón derecho, mueva el ratón y suéltelo\r\n"
            L"  ・← {kb.nav_back}　→ {kb.nav_forward}　↑ {kb.prev_archive}　↓ {kb.next_archive}　↑↓ {kb.nav_up}　↓← {kb.last_page}　↓→ {kb.first_page}\r\n"
            L"  ・Pulse Esc o haga clic izquierdo mientras dibuja para cancelar\r\n"
            L"  ・En la pestaña \"{settings.tab.gesture}\" de la configuración puede cambiar los gestos o dibujar también con el botón izquierdo\r\n"},
        {L"help.text.view",
            L"■ Vista de doble página\r\n"
            L"  ・En modo automático, las imágenes verticales se muestran en doble página, las horizontales solas\r\n"
            L"  ・Presione 1 para Única, 2 para Doble, 3 para Automático\r\n"
            L"  ・{kb.binding} (B): {kb.bind_ltr} / {kb.bind_rtl}\r\n"
            L"\r\n"
            L"■ Zoom (Ampliar / Reducir)\r\n"
            L"  ・Mantenga Ctrl y use la rueda del ratón para un zoom suave\r\n"
            L"  ・También puede hacer zoom suave girando la rueda mientras la mantiene pulsada\r\n"
            L"  ・Ctrl+0 restablece el zoom al 100%. Para ver el tamaño real, use \"{kb.original}\"\r\n"
            L"  ・El botón del candado junto al zoom activa o desactiva «{settings.keepzoom}» (clic derecho en el zoom hace lo mismo)\r\n"
            L"\r\n"
            L"■ Rotación\r\n"
            L"  ・Rote imágenes con el botón de la barra de herramientas o Ctrl+R\r\n"
            L"  ・La rotación se mantiene al cambiar de página dentro del mismo libro o carpeta (se desactiva con «{settings.keeprotation}» en la configuración). No se puede rotar mientras se muestran dos páginas\r\n"
            L"\r\n"
            L"■ Pantalla completa\r\n"
            L"  ・Presione F11 para alternar pantalla completa\r\n"
            L"  ・Presione Esc para volver a la vista normal\r\n"
            L"  ・{menu.simple_mode} (X): oculta las barras y deja solo la barra lateral\r\n"
            L"  ・El botón a la derecha de la barra de navegación, con forma de ventana con un panel inferior, oculta solo la lista de archivos y amplía el árbol hasta abajo. Púlselo otra vez para recuperarla. Puede seguir pasando páginas\r\n"
            L"  ・El botón contiguo, con forma de ventana con un panel superior, oculta solo la barra del visor. Púlselo otra vez para recuperarla\r\n"
            L"  ・El doble clic también alterna la pantalla completa (en las zonas con una acción asignada se ejecuta esa acción; de forma predeterminada solo el centro alterna la pantalla completa)\r\n"
            L"\r\n"
            L"■ Barras\r\n"
            L"  ・En \"{settings.display}\" de la configuración puede ocultar la barra de direcciones y la barra de estado\r\n"
            L"  ・La barra de direcciones (donde puede escribir una ruta para ir a ella) está oculta al principio. Active «{settings.showaddress}» para mostrarla\r\n"
            L"  ・Active allí \"{settings.autohidetoolbar}\" para mostrar la barra solo con el cursor en la parte superior del panel derecho; la imagen ocupa todo el panel\r\n"
            L"\r\n"
            L"■ Indicador de páginas\r\n"
            L"  ・Lleve el cursor a la parte inferior del visor para mostrar el indicador. Haga clic o arrastre para ir a una página; aparecen una miniatura y el número de página\r\n"
            L"  ・Se desactiva con «{settings.pagegauge}» en la pestaña «{settings.display}» de la configuración\r\n"
            L"  ・Active «{settings.pagegaugealways}» para mantener debajo de la imagen una barra fina con el número de página. La imagen se ajusta por encima, sin solaparse. No aparece con vídeos ni cuando solo hay una imagen\r\n"
            L"\r\n"
            L"■ Ocultar el cursor\r\n"
            L"  ・Si no mueve el ratón sobre la imagen durante 3 segundos, desaparecen el cursor y la indicación de la zona de clic. Vuelven al moverlo. Los clics y la rueda siguen funcionando mientras está oculto\r\n"
            L"  ・Se desactiva con «{settings.hidecursor}» en la pestaña «{settings.display}» de la configuración\r\n"
            L"\r\n"
            L"■ Táctil\r\n"
            L"  ・Pellizque para hacer zoom, deslice de lado para la página anterior/siguiente y arrastre para mover una imagen ampliada\r\n"
            L"\r\n"
            L"■ Pasar página automáticamente\r\n"
            L"  ・Inícielo o deténgalo con el botón de reproducir de la barra del visor o con la tecla A. Haga clic derecho en el botón para elegir el intervalo (de 1 a 60 segundos)\r\n"
            L"  ・Active «Aleatorio» en el menú para mostrar cada vez una página al azar de la carpeta o el archivo actual (puede repetirse y no se detiene). Al pasar páginas a mano se mantiene el orden normal\r\n"
            L"  ・Si pasa una página usted mismo, sigue funcionando y la espera vuelve a empezar. Al final de un libro sigue «{settings.wrap}» (se detiene si está desactivado)\r\n"
            L"  ・Espera en las páginas de vídeo y audio y mientras se muestra una lista de miniaturas\r\n"
            L"\r\n"
            L"■ {corr.title}\r\n"
            L"  ・Pulse E, o «{settings.correction.open}» en «{corr.title}», en la pestaña «{settings.display}» de la configuración, para abrir la ventana. Puede pasar páginas con ella abierta y los cambios se ven al momento. Los archivos originales no cambian\r\n"
            L"  ・Elija el «{corr.preset}» más parecido y ajústelo con los controles. Con clic derecho en un control vuelve a su valor inicial. «{corr.save}» guarda sus propios ajustes\r\n"
            L"  ・Mayús+E activa y desactiva la corrección. Con «{corr.own}», los valores de ese libro se recuerdan aparte\r\n"
            L"  ・El botón de la barra está oculto al principio (muéstrelo editando la barra). No afecta a los vídeos ni a las miniaturas\r\n"
            L"\r\n"
            L"■ {settings.aiupscale}\r\n"
            L"  ・La IA es «waifu2x». Entrenada con muchas ilustraciones, redibuja la imagen al doble de ancho y alto, aclara líneas y texto borrosos y elimina el ruido JPEG. Está pensada para manga e ilustraciones; las fotos pueden perder textura fina\r\n"
            L"  ・Solo afecta a las imágenes mostradas a mayor tamaño que el original. Para imágenes pequeñas, active «{settings.enlarge}» o amplíe con el zoom. Las imágenes mayores que la pantalla se muestran reducidas, así que no cambian\r\n"
            L"  ・Primero aparece la imagen normal y se sustituye cuando el resultado está listo. Se ejecuta en la GPU de este PC y no se envía nada por internet. Se necesita una GPU compatible con Vulkan. Los archivos originales no cambian\r\n"
            L"  ・No afecta a PDF, vídeos, imágenes animadas, imágenes con transparencia ni imágenes de más de unos 4,2 megapíxeles. Asigne una tecla en «{settings.tab.shortcuts}», en la configuración, para comparar\r\n"
            L"\r\n"
            L"■ Separar / devolver el visor\r\n"
            L"  ・El botón del extremo derecho de la barra del visor separa el visor en su propia ventana. Al cerrar esa ventana vuelve a su sitio. En esa ventana, la barra aparece solo al llevar el cursor arriba. Active «{settings.detachedtoolbar}» en la pestaña «{settings.display}» de la configuración para mantenerla visible (salvo con vídeos y en pantalla completa)\r\n"},
        {L"help.text.tree",
            L"■ Cuatro modos\r\n"
            L"  ・Modo normal: Muestra favoritos, carpetas frecuentes y unidades\r\n"
            L"  ・Modo estantería: Muestra solo los archivos y carpetas que ha registrado\r\n"
            L"    Puede crear estanterías para organizarlos\r\n"
            L"  ・Modo historial: Lista los comprimidos, vídeos y audios abiertos, más recientes primero\r\n"
            L"  ・Modo ★: Muestra lo que has puntuado, agrupado por estrellas\r\n"
            L"  ・En modo simple, los botones pequeños sobre el árbol cambian de modo, abren los ajustes y pueden mostrar la barra del visor\r\n"
            L"  ・En modo simple con la barra lateral oculta, también se puede ocultar la fila de botones pequeños (ajustes). Aparece al llevar el cursor al borde superior de la ventana\r\n"
            L"  ・⤒ {ui.treetop}　○ {ui.treereveal}　⤓ {ui.treebottom}\r\n"
            L"\r\n"
            L"■ Favoritos\r\n"
            L"  ・Haga clic derecho en una carpeta o comprimido y seleccione \"{ctx.addfav}\"\r\n"
            L"  ・Para quitarlo, clic derecho y \"{ctx.removefav}\" (el archivo no se elimina)\r\n"
            L"\r\n"
            L"■ Estantería\r\n"
            L"  ・Clic derecho y \"{ctx.addshelf}\" para añadir a una estantería\r\n"
            L"  ・Clic derecho en una carpeta y \"{ctx.shelfascat}\" para añadir\r\n"
            L"    a la vez las carpetas, comprimidos e imágenes que contiene\r\n"
            L"  ・Una estantería creada así sigue a la carpeta: si su contenido cambia, se actualiza la próxima vez que se muestra\r\n"
            L"\r\n"
            L"■ Puntuación con estrellas (1–5)\r\n"
            L"  ・Pasa el cursor por las cinco estrellas de la barra del visor y haz clic para puntuar el libro o la imagen que estás viendo. Haz clic en el mismo número para quitarla (también con Ctrl+1 a 5 o clic derecho, «{ctx.rate}»)\r\n"
            L"  ・El botón ★ de la barra de navegación muestra la pantalla ★: como la estantería, con un estante por cada número de estrellas. Haz clic en un elemento para abrirlo en su ubicación. En un archivo comprimido o PDF se puntúa el archivo entero\r\n"
            L"  ・Se desactiva con «{settings.starrating}» en la pestaña «{settings.display}» de la configuración. Las puntuaciones se conservan\r\n"
            L"\r\n"
            L"■ NAS y otros equipos (red)\r\n"
            L"  ・Abra «{tree.network}», debajo de las unidades del árbol, para ver los NAS y equipos de su red (puede tardar unos 30 segundos en encontrarlos todos)\r\n"
            L"  ・Si el suyo no aparece, haga clic en «{net.add}» e introduzca su nombre o dirección IP. Para quitarlo, haga clic derecho y elija «{net.remove}»\r\n"
            L"  ・Si hace falta una contraseña, Windows la pedirá. No se guarda en la configuración de karikari\r\n"
            L"  ・Si aparece «{net.offline}», contraiga el elemento y vuelva a expandirlo para reintentar\r\n"
            L"\r\n"
            L"■ Filtrar el árbol\r\n"
            L"  ・Escriba en el cuadro de la fila del encabezado para dejar solo los elementos cuyo nombre contiene el texto\r\n"
            L"  ・Modo normal: Busca dentro de las carpetas abiertas (no dentro de las cerradas)\r\n"
            L"  ・Modo estantería: Busca en todas sus estanterías y en los libros que contienen\r\n"
            L"  ・Las coincidencias aparecen en negrita. Vacíe el cuadro para volver\r\n"
            L"  ・Al cambiar de modo, el cuadro se vacía\r\n"},
        {L"help.text.file",
            L"■ Lista de archivos\r\n"
            L"  ・Use los botones superiores para cambiar entre vista de lista y cuadrícula (miniaturas)\r\n"
            L"  ・En la cuadrícula, use Ctrl+rueda, o gire la rueda mientras la pulsa, para cambiar el tamaño de las miniaturas\r\n"
            L"  ・{nav.hover} (P): aparece al pasar el ratón sobre una imagen o un comprimido\r\n"
            L"\r\n"
            L"■ Cambiar nombre\r\n"
            L"  ・Seleccione un archivo o carpeta y presione F2 para editar el nombre\r\n"
            L"\r\n"
            L"■ Eliminar archivos\r\n"
            L"  ・Presione Suprimir o use el menú contextual para eliminar\r\n"
            L"  ・Los archivos eliminados van a la Papelera. Donde no está disponible (red, etc.),\r\n"
            L"    se pide confirmación antes de eliminarlos definitivamente\r\n"
            L"\r\n"
            L"■ Filtrar archivos\r\n"
            L"  ・Escriba en el campo situado encima de la lista de archivos\r\n"
            L"    para mostrar solo los archivos que coincidan\r\n"
            L"\r\n"
            L"■ Buscar en subcarpetas (filtro profundo)\r\n"
            L"  ・Pulsa el botón de lupa a la derecha del cuadro de filtro del árbol (Ctrl+Shift+F) para que el cuadro busque en profundidad. Púlsalo de nuevo para volver\r\n"
            L"  ・Escribe parte de un nombre y pulsa Enter para recorrer todas las carpetas bajo la carpeta seleccionada en el árbol (no busca dentro de los comprimidos)\r\n"
            L"  ・El árbol muestra solo el camino hasta esa carpeta y las carpetas, comprimidos, imágenes y vídeos cuyo nombre coincide, en negrita\r\n"
            L"  ・Haz clic en una fila para abrirla como en el árbol normal (una imagen abre su carpeta y se muestra)\r\n"
            L"  ・Haz clic derecho en una carpeta y elige «Buscar en esta carpeta…» para buscar desde allí\r\n"
            L"  ・Las palabras separadas por espacios deben estar todas en el nombre. Esc detiene; vaciar el cuadro devuelve el árbol\r\n"},
        {L"help.text.settings",
            L"  ・El idioma y el tema ({settings.theme.light} / {settings.theme.dark}) cambian al elegirlos\r\n"
            L"    y se guardan al pulsar \"{settings.ok}\"\r\n"
            L"  ・Los demás ajustes se aplican al pulsar \"{settings.ok}\"\r\n"
            L"\r\n"
            L"■ Cambiar atajos de teclado\r\n"
            L"  ・Personalice todas las teclas en la pestaña \"{settings.tab.shortcuts}\" de la configuración\r\n"
            L"  ・Puede asignar varias teclas a una misma acción\r\n"
            L"  ・También puede asignar botones del ratón, rueda, F13-F24 y teclas multimedia\r\n"
            L"\r\n"
            L"■ Cambiar los gestos del ratón\r\n"
            L"  ・Añada, edite y quite gestos en la pestaña \"{settings.tab.gesture}\". Dibújelos o use los botones de flecha\r\n"
            L"  ・También puede elegir el botón (derecho o izquierdo), si se muestra el trazo y su color\r\n"
            L"  ・El menú contextual del panel derecho (visor y lista) está desactivado por defecto. Puede activarlo en esta pestaña\r\n"
            L"\r\n"
            L"■ Elegir y reordenar los botones de las barras\r\n"
            L"  ・Pulse «{toolbar.edit}» en «{settings.toolbarbuttons}», en la pestaña «{settings.display}». La configuración se guarda y se cierra, y empieza la edición\r\n"
            L"  ・Arrastre los botones para moverlos. Haga clic derecho en una barra para mostrarlos u ocultarlos (ahí está también «{toolbar.reset}»)\r\n"
            L"  ・Al terminar, pulse «{toolbar.done}» o la tecla Esc\r\n"},
    };
}

static void LoadPtBR()
{
    g_strings = {
        {L"tree.desktop",    L"Área de Trabalho"},
        {L"tree.downloads",  L"Downloads"},
        {L"tree.documents",  L"Documentos"},
        {L"tree.pictures",   L"Imagens"},
        {L"tree.videos",     L"Vídeos"},
        {L"tree.music",      L"Músicas"},
        {L"tree.localdisk",  L"Disco Local"},
        {L"tree.network", L"Rede"},
        {L"net.searching", L"Procurando…"},
        {L"net.none", L"Nada encontrado"},
        {L"net.add", L"Adicionar NAS ou pasta compartilhada…"},
        {L"net.rescan", L"Procurar novamente"},
        {L"net.remove", L"Remover da lista"},
        {L"net.addtitle", L"Adicionar NAS ou pasta compartilhada"},
        {L"net.prompt", L"Nome ou IP do NAS (ex.: 192.168.1.10)"},
        {L"net.badname", L"Este nome não pode ser usado"},
        {L"net.offline", L"Não foi possível conectar"},
        {L"net.denied", L"Acesso negado"},
        {L"list.name",       L"Nome"},
        {L"list.size",       L"Tamanho"},
        {L"list.type",       L"Tipo"},
        {L"list.date",       L"Data de modificação"},
        {L"list.filter",     L"Filtro"},
        {L"type.folder",     L"Pasta"},
        {L"type.file",       L"Arquivo"},
        {L"type.jpeg",       L"Imagem JPEG"},
        {L"type.png",        L"Imagem PNG"},
        {L"type.svg",        L"Imagem SVG"},
        {L"type.psd",        L"Imagem PSD"},
        {L"type.gif",        L"Imagem GIF"},
        {L"type.bmp",        L"Imagem BMP"},
        {L"type.webp",       L"Imagem WebP"},
        {L"type.avif",       L"Imagem AVIF"},
        {L"type.tiff",       L"Imagem TIFF"},
        {L"type.ico",        L"Ícone"},
        {L"type.zip",        L"Arquivo ZIP"},
        {L"type.7z",         L"Arquivo 7z"},
        {L"type.rar",        L"Arquivo RAR"},
        {L"type.lzh",        L"Arquivo LZH"},
        {L"type.pdf",        L"Documento PDF"},
        {L"type.epub",       L"Livro digital EPUB"},
        {L"ctx.fullscreen",      L"Tela cheia"},
        {L"ctx.copyimage",       L"Copiar imagem"},
        {L"ctx.copypath",        L"Copiar caminho"},
        {L"ctx.copyparentpath",  L"Copiar caminho da pasta superior"},
        {L"ctx.openassoc",       L"Abrir com app padrão"},
        {L"ctx.explorer",        L"Mostrar no Explorador"},
        {L"ctx.addfav",          L"Adicionar aos favoritos"},
        {L"ctx.removefav",       L"Remover dos favoritos"},
        {L"ctx.removehistory",   L"Remover do histórico"},
        {L"ui.stars",          L"Com estrela"},
        {L"settings.toolbarbuttons", L"Mudar os botões do topo da tela"},
        {L"toolbar.edit", L"Mudar..."},
        {L"corr.title", L"Correção de imagem"},
        {L"corr.on", L"Aplicar correção"},
        {L"corr.own", L"Usar ajustes próprios para este livro"},
        {L"corr.preset", L"Predefinição"},
        {L"corr.preset.custom", L"(Manual)"},
        {L"corr.preset.none", L"Sem correção"},
        {L"corr.preset.line", L"Realçar linhas fracas"},
        {L"corr.preset.yellow", L"Livro amarelado"},
        {L"corr.preset.dark", L"Digitalização escura"},
        {L"corr.preset.night", L"Leitura noturna"},
        {L"corr.save", L"Salvar..."},
        {L"corr.savename", L"Nome da predefinição"},
        {L"corr.delete", L"Excluir"},
        {L"corr.tab.basic", L"Básico"},
        {L"corr.tab.color", L"Cor"},
        {L"corr.tab.tone", L"Tom"},
        {L"corr.tab.edge", L"Bordas"},
        {L"corr.auto", L"Automático"},
        {L"corr.brightness", L"Brilho"},
        {L"corr.contrast", L"Contraste"},
        {L"corr.sharpen", L"Nitidez"},
        {L"corr.gray", L"Preto e branco"},
        {L"corr.tone", L"Cor"},
        {L"corr.tone.color", L"Original"},
        {L"corr.tone.gray", L"Preto e branco"},
        {L"corr.tone.sepia", L"Sépia"},
        {L"corr.paper", L"Remover amarelado"},
        {L"corr.temperature", L"Temperatura"},
        {L"corr.saturation", L"Saturação"},
        {L"corr.invert", L"Inverter claro e escuro"},
        {L"corr.gamma", L"Gama"},
        {L"corr.inblack", L"Preto de entrada"},
        {L"corr.inwhite", L"Branco de entrada"},
        {L"corr.outblack", L"Preto de saída"},
        {L"corr.outwhite", L"Branco de saída"},
        {L"corr.curve", L"Curva de tons"},
        {L"corr.ch.all", L"Tudo"},
        {L"corr.ch.red", L"Vermelho"},
        {L"corr.ch.green", L"Verde"},
        {L"corr.ch.blue", L"Azul"},
        {L"corr.curvereset", L"Redefinir curva"},
        {L"corr.curvenote", L"Clique na linha para adicionar um ponto e arraste para movê-lo. Clique com o botão direito em um ponto para removê-lo. A forma cinza mostra a distribuição de brilho da página atual"},
        {L"corr.radius", L"Raio"},
        {L"corr.threshold", L"Limiar"},
        {L"corr.blur", L"Desfoque"},
        {L"corr.compare", L"Segure para ver o original"},
        {L"corr.reset", L"Redefinir"},
        {L"corr.close", L"Fechar"},
        {L"settings.correction.open", L"Abrir..."},
        {L"kb.correction", L"Janela de correção de imagem"},
        {L"kb.correction_toggle", L"Ligar/desligar correção de imagem"},
        {L"settings.toolbarbuttons.note", L"Oculte os botões que não usa ou mude a ordem deles. Esta janela se fecha (as alterações são salvas) e as instruções aparecem na tela"},
        {L"settings.correction.note", L"Facilita a leitura de linhas fracas, páginas amareladas e digitalizações escuras. Os arquivos originais não são alterados"},
        {L"toolbar.help.title", L"Editando os botões das barras"},
        {L"toolbar.help", L"• Mover: arraste um botão com o botão esquerdo (para qualquer lado)\n• Ocultar / mostrar: clique com o botão direito na barra e altere as marcas\n• Desfazer tudo: \"Restaurar botões padrão\" no menu do botão direito\n\nAo terminar, pressione o botão abaixo ou a tecla Esc"},
        {L"toolbar.done", L"Concluir edição"},
        {L"toolbar.zoomnumber", L"Porcentagem de zoom"},
        {L"toolbar.pagenumber", L"Número da página"},
        {L"toolbar.reset", L"Restaurar botões padrão"},
        {L"toolbar.arrangetip", L"Arraste para reorganizar, botão direito para mostrar ou ocultar (Esc para terminar)"},
        {L"viewer.detach",     L"Separar o visualizador em uma janela própria"},
        {L"viewer.attach",     L"Devolver o visualizador à janela principal"},
        {L"ctx.removestar",    L"Remover estrela"},
        {L"stars.unrated", L"Sem avaliação"},
        {L"ctx.rate", L"Avaliar"},
        {L"ctx.rateclear", L"Remover avaliação"},
        {L"status.ratingRemoved", L"Avaliação removida"},
        {L"stars.empty",       L"Nada ainda (avalie com as estrelas acima do visualizador)"},
        {L"history.empty",     L"Ainda não há histórico"},
        {L"dlg.starsclear",    L"Remover todas as estrelas?"},
        {L"ctx.removemissingstars", L"Remover estrelas não encontradas (%d)"},
        {L"dlg.removemissingstars", L"Remover %d estrelas cujos arquivos não foram encontrados?"},
        {L"shelf.empty",         L"Esta estante ainda não tem livros"},
        {L"shelf.books",         L"%d livros"},
        {L"folder.empty",        L"Esta pasta está vazia"},
        {L"shelf.none",          L"Ainda não há estantes"},
        {L"ctx.rename",          L"Renomear"},
        {L"ctx.delete",          L"Excluir"},
        {L"ctx.properties",      L"Propriedades"},
        {L"open.media", L"Imagens, compactados, vídeo e áudio"},
        {L"open.all", L"Todos os arquivos"},
        {L"dlg.confirm",    L"Confirmar"},
        {L"dlg.delete",     L"Excluir \"%s\"?"},
        {L"dlg.settings",   L"Configurações"},
        {L"status.cantplay",     L"Não é possível reproduzir (coloque libmpv-2.dll)"},
        {L"status.cantopen",     L"Não é possível abrir o arquivo (7z.dll não encontrado)"},
        {L"notice.extract",      L"Extraia todo o arquivo zip antes de executar o karikari.\n\nAo executar de dentro do zip, os arquivos necessários não podem ser carregados, arquivos compactados e vídeos não abrem e as configurações não são mantidas."},
        {L"notice.missing",      L"Não foi possível carregar um arquivo necessário e os arquivos compactados não podem ser abertos.\nColoque-o na mesma pasta que karikari.exe."},
        {L"status.loading",      L"Carregando..."},
        {L"status.loadfailed", L"Não é possível carregar a imagem (corrompida ou não suportada)"},
        {L"status.encrypted", L"Arquivos com senha não são suportados"},
        {L"status.nofiles", L"Nenhum arquivo para exibir"},
        {L"status.notfound", L"Arquivo não encontrado"},
        {L"viewer.zone.prevpage", L"Página anterior"},
        {L"viewer.zone.nextpage", L"Próxima página"},
        {L"viewer.zone.prevbook", L"Arquivo anterior"},
        {L"viewer.zone.nextbook", L"Próximo arquivo"},
        {L"viewer.zone.prevfolder", L"Pasta anterior"},
        {L"viewer.zone.nextfolder", L"Próxima pasta"},
        {L"status.nospace", L"Espaço em disco insuficiente para abrir o arquivo interno"},
        {L"nav.history",    L"Histórico"},
        {L"nav.favorites",  L"Favoritos"},
        {L"ui.folder",      L"Pasta"},
        {L"ui.treetop",     L"Ir para o início"},
        {L"ui.treebottom",  L"Ir para o fim"},
        {L"ui.treereveal",  L"Mostrar local atual"},
        {L"ui.address",     L" Endereço(A)"},
        {L"ui.bookshelf",   L"Estante"},
        {L"ui.history",     L"Histórico"},
        {L"ui.settings",    L"Configurações"},
        {L"ui.help",        L"Ajuda"},
        {L"nav.back",       L"Voltar"},
        {L"nav.forward",    L"Avançar"},
        {L"nav.up",         L"Acima"},
        {L"nav.simple_viewertb", L"Mostrar barra do visualizador (modo simples)"},
        {L"nav.refresh",    L"Atualizar"},
        {L"nav.list",       L"Lista"},
        {L"nav.grid",       L"Grade"},
        {L"nav.hover",      L"Pré-visualização"},
        {L"nav.toggle_bars", L"Ocultar barras"},
        {L"nav.toggle_sidebar", L"Ocultar barra lateral"},
        {L"nav.toggle_viewertb", L"Ocultar a barra do visualizador"},
        {L"nav.toggle_navbar", L"Ocultar barra de navegação"},
        {L"nav.toggle_addressbar", L"Mostrar/ocultar barra de endereço"},
        {L"menu.open",        L"Abrir..."},
        {L"menu.open_folder", L"Abrir pasta..."},
        {L"menu.simple_mode", L"Modo simples"},
        {L"kb.fit_window",  L"Ajustar à janela"},
        {L"kb.fit_width",   L"Ajustar à largura"},
        {L"kb.fit_height",  L"Ajustar à altura"},
        {L"kb.original",    L"Tamanho original"},
        {L"kb.zoom_in",     L"Ampliar"},
        {L"kb.zoom_out",    L"Reduzir"},
        {L"kb.view_auto",   L"Automático"},
        {L"kb.view_single", L"Página única"},
        {L"kb.view_spread", L"Página dupla"},
        {L"kb.binding",     L"Direção de encadernação"},
        {L"kb.rotate",      L"Girar à direita"},
        {L"kb.prev_page",      L"Página anterior"},
        {L"kb.next_page",      L"Próxima página"},
        {L"kb.first_page",     L"Primeira página"},
        {L"kb.last_page",      L"Última página"},
        {L"kb.prev_archive",   L"Arquivo anterior"},
        {L"kb.next_archive",   L"Próximo arquivo"},
        {L"kb.nav_back",       L"Voltar"},
        {L"kb.nav_forward",    L"Avançar"},
        {L"kb.nav_up",         L"Pasta pai"},
        {L"kb.open_item",      L"Abrir/Expandir"},
        {L"kb.fullscreen",     L"Tela cheia"},
        {L"kb.zoom_reset",     L"Redefinir zoom"},
        {L"kb.copy_image",     L"Copiar imagem"},
        {L"kb.rotate_ccw",     L"Girar à esquerda"},
        {L"kb.rename",         L"Renomear"},
        {L"kb.delete_file",    L"Excluir arquivo"},
        {L"kb.play_pause",     L"Reproduzir/Pausar"},
        {L"kb.refresh",        L"Atualizar"},
        {L"kb.help",           L"Ajuda"},
        {L"kb.escape",         L"Sair da tela cheia"},
        {L"kb.bookshelf",      L"Alternar estante"},
        {L"kb.history",        L"Alternar histórico"},
        {L"kb.stars",         L"Alternar com estrela"},
        {L"kb.keep_zoom",     L"Manter zoom"},
        {L"kb.simple_viewer_toolbar", L"Mostrar barra do visualizador (modo simples)"},
        {L"kb.list_view",      L"Visão em lista"},
        {L"kb.grid_view",      L"Visão em grade"},
        {L"kb.hover_preview",  L"Pré-visualização"},
        {L"kb.settings",       L"Configurações"},
        {L"kb.view_cycle",     L"Alternar modo de exibição"},
        {L"kb.image_only",    L"Só imagem (modo simples + ocultar barra lateral)"},
        {L"kb.page_list",     L"Lista de miniaturas"},
        {L"kb.search",     L"Filtro profundo"},
        {L"ui.search",     L"Filtro profundo (pesquisar em subpastas)"},
        {L"search.cue",     L"Pesquisar em “%s”…"},
        {L"search.running",     L"Pesquisando…"},
        {L"search.count",     L"%d encontrados"},
        {L"search.limit",     L"%d encontrados (limite)"},
        {L"ctx.searchhere",     L"Pesquisar nesta pasta…"},
        {L"kb.slideshow",     L"Virar página automaticamente"},
        {L"kb.detach_viewer",  L"Separar / devolver o visualizador"},
        {L"kb.rate_1", L"Avaliar com 1 estrela"},
        {L"kb.rate_2", L"Avaliar com 2 estrelas"},
        {L"kb.rate_3", L"Avaliar com 3 estrelas"},
        {L"kb.rate_4", L"Avaliar com 4 estrelas"},
        {L"kb.rate_5", L"Avaliar com 5 estrelas"},
        {L"kb.slideshow_shuffle",     L"Virada automática aleatória"},
        {L"slideshow.shuffle",     L"Aleatório"},
        {L"slideshow.interval",     L"Intervalo da virada automática"},
        {L"slideshow.seconds",     L"%d segundos"},
        {L"slideshow.second1",     L"%d segundo"},
        {L"slideshow.tip",     L"Clique com o botão direito para escolher o intervalo"},
        {L"kb.bind_ltr",       L"Encadernação à esquerda"},
        {L"kb.bind_rtl",       L"Encadernação à direita"},
        {L"ctx.addshelf",       L"Adicionar à estante"},
        {L"ctx.removeshelf",    L"Remover da estante"},
        {L"ctx.newshelf",       L"Criar nova estante..."},
        {L"ctx.shelfascat",     L"Adicionar pasta como estante"},
        {L"ctx.shelfname",      L"Criar nova estante"},
        {L"ctx.shelfprompt",    L"Digite o nome da estante:"},
        {L"ctx.deleteshelf",    L"Excluir esta estante"},
        {L"sort.asc",           L"Crescente"},
        {L"sort.desc",          L"Decrescente"},
        {L"ui.clearall",        L"Excluir tudo"},
        {L"ui.renamethis",      L"Renomear"},
        {L"ui.filter",          L"Filtro..."},
        {L"edit.undo", L"Desfazer"},
        {L"edit.cut", L"Recortar"},
        {L"edit.copy", L"Copiar"},
        {L"edit.paste", L"Colar"},
        {L"edit.delete", L"Excluir"},
        {L"edit.selectall", L"Selecionar tudo"},
        {L"drive.network",      L"Unidade de rede"},
        {L"drive.removable",    L"Disco removível"},
        {L"drive.cdrom",        L"Unidade CD/DVD"},
        {L"drive.local",        L"Disco local"},
        {L"media.repeat.off",   L"Repetição: não"},
        {L"media.repeat.one",   L"Repetição: este arquivo"},
        {L"media.repeat.next",  L"Repetição: continuar com o próximo vídeo ou áudio"},
        {L"media.autoplay",     L"Reprodução automática"},
        {L"media.speed",        L"Velocidade de reprodução"},
        {L"media.volume",       L"Volume"},
        {L"dlg.bookshelfclear", L"Excluir todos os registros da estante?"},
        {L"dlg.shelfdelete", L"Excluir esta estante? (Os arquivos não serão excluídos.)"},
        {L"dlg.historyclear",   L"Limpar todo o histórico?"},
        {L"group.today",        L"Hoje"},
        {L"group.yesterday",    L"Ontem"},
        {L"group.thisweek",     L"Esta semana"},
        {L"group.lastweek",     L"Semana passada"},
        {L"group.older",        L"Anterior"},
        // Diálogo de configurações
        {L"settings.tab.general",   L"Geral"},
        {L"settings.tab.shortcuts", L"Atalhos"},
        {L"settings.nav",           L"Navegação"},
        {L"settings.wrap",          L"Repetir nas extremidades"},
        {L"settings.spreadfirst",   L"Mostrar primeira página sozinha"},
        {L"settings.spreadfirst.note", L"Na visualização de duas páginas, só a primeira página (a capa) aparece sozinha"},
        {L"settings.reversepage",   L"Usar a direita para a próxima página (botões de página e cliques esquerda/direita na tela)"},
        {L"settings.clickzones",    L"Usar cliques na imagem"},
        {L"settings.zonemore", L"Mais áreas (20 nas bordas)"},
        {L"settings.gesture",      L"Usar gestos do mouse"},
        {L"settings.gesturetrail", L"Mostrar o traço do gesto"},
        {L"settings.gesturecolor", L"Cor do traço"},
        {L"settings.gesturecolor.orange", L"Laranja"},
        {L"settings.gesturecolor.green", L"Verde"},
        {L"settings.gesturecolor.cyan", L"Ciano"},
        {L"settings.gesturecolor.red", L"Vermelho"},
        {L"settings.gesturecolor.yellow", L"Amarelo"},
        {L"settings.gesturecolor.system", L"Cor de destaque do Windows"},
        {L"settings.viewermenu", L"Mostrar o menu do botão direito no painel direito (visualizador e lista)"},
        {L"settings.gesturebutton", L"Botão do gesto"},
        {L"settings.gesturebutton.right", L"Botão direito"},
        {L"settings.gesturebutton.left", L"Botão esquerdo (só visualizador)"},
        {L"settings.gesturebutton.both", L"Direito e esquerdo (esquerdo só no visualizador)"},
        {L"settings.tab.gesture", L"Gestos do mouse"},
        {L"settings.tab.click", L"Cliques na tela"},
        {L"settings.zone.none", L"Nenhum"},
        {L"settings.zone.help", L"A imagem é dividida em áreas; escolha a ação do clique esquerdo para cada área fora do centro. No centro, o clique duplo alterna a tela cheia e arrastar move a imagem."},
        {L"settings.zone.edge", L"Tamanho das áreas de clique (%). Um valor menor estreita as áreas esquerda/direita e superior/inferior e aumenta o centro, que não faz nada"},
        {L"settings.zone.prevbook", L"Arquivo compactado / pasta anterior"},
        {L"settings.zone.nextbook", L"Próximo arquivo compactado / pasta"},
        {L"settings.gesture.add", L"Adicionar"},
        {L"settings.gesture.edit", L"Editar"},
        {L"settings.gesture.remove", L"Remover"},
        {L"settings.gesture.reset", L"Restaurar gestos"},
        {L"settings.gesture.draw", L"Desenhe aqui arrastando com um botão do mouse"},
        {L"settings.gesture.clear", L"Limpar"},
        {L"settings.gesture.title", L"Editar gesto"},
        {L"settings.gesture.limit", L"Até 4 traços. Não é possível repetir a mesma direção seguida"},
        {L"settings.fileload",      L"Carregamento de arquivos"},
        {L"settings.recursive",     L"Mostrar imagens de subpastas"},
        {L"settings.recursive.note", L"Ao abrir uma pasta, as imagens das subpastas também aparecem na lista"},
        {L"settings.media",         L"Mídia"},
        {L"settings.autoplay",      L"Reprodução automática"},
        {L"settings.perf",          L"Desempenho"},
        {L"settings.memsection",    L"Memória"},
        {L"settings.cache",         L"Limite de cache"},
        {L"settings.cache.note", L"Limite de memória para guardar as imagens pré-carregadas. Quanto maior, mais rápido ao voltar a páginas anteriores"},
        {L"settings.thumbdisksection", L"Miniaturas salvas"},
        {L"settings.thumbdisk",     L"Salvar capas de arquivos e pastas no disco (aparecem mais rápido)"},
        {L"settings.thumbdiskmb",   L"Limite (MB)"},
        {L"settings.thumbdiskused", L"Em uso: %s"},
        {L"settings.thumbdiskclear",L"Excluir miniaturas salvas"},
        {L"settings.thumbdisknote",  L"Ao passar do limite, as menos usadas recentemente são excluídas automaticamente."},
        {L"settings.thumbdiskclearconfirm", L"Excluir todas as miniaturas salvas (%s)?\n\nAs imagens e os arquivos originais não são excluídos.\nAs miniaturas são criadas de novo na próxima exibição (o que demora um pouco mais)."},
        {L"settings.display",       L"Exibição"},
        {L"settings.uisection", L"Interface"},
        {L"settings.enlarge",       L"Ampliar imagens pequenas ao ajustar à janela"},
        {L"settings.archivelist",   L"Mostrar miniaturas ao abrir um arquivo compactado"},
        {L"settings.keepzoom",      L"Manter o zoom ao mudar de página (a próxima é exibida a partir do início da leitura)"},
        {L"settings.keeprotation",  L"Manter a rotação dentro do mesmo livro ou pasta"},
        {L"settings.theme", L"Tema"},
        {L"settings.theme.light", L"Claro"},
        {L"settings.theme.dark", L"Escuro"},
        {L"settings.checkupdate", L"Verificar atualizações ao iniciar"},
        {L"settings.language", L"Idioma"},
        {L"settings.updates", L"Atualizações"},
        {L"notice.openfail", L"Não foi possível abrir o navegador. Abra esta página:"},
        {L"notice.copyurl", L"Copiar URL"},
        {L"settings.threshold",     L"Vertical até (largura/altura)"},
        {L"settings.threshold.note", L"No modo Automático, páginas com largura ÷ altura igual ou menor que este valor contam como retrato e aparecem lado a lado"},
        {L"settings.thumbsize",     L"Tamanho da miniatura"},
        {L"settings.thumbsize.note", L"Tamanho das imagens na visualização em grade (lista de miniaturas)"},
        {L"settings.previewsize",   L"Tamanho da pré-visualização"},
        {L"settings.previewsize.note", L"Com a prévia ligada na barra de navegação, tamanho da prévia que aparece ao deixar o cursor sobre uma imagem ou arquivo compactado na árvore ou nas listas"},
        {L"settings.fontsize",      L"Tamanho da fonte"},
        {L"settings.fontsize.note", L"Tamanho do texto da lateral esquerda e da parte de baixo: árvore, lista de arquivos, histórico, barra de status etc."},
        {L"settings.navbarscale",      L"Tamanho dos botões da barra de navegação (%)"},
        {L"settings.navbarscale.note", L"Tamanho dos botões da linha superior (voltar, avançar, estante, configurações etc.). De 50 a 100; 100 é o tamanho original"},
        {L"settings.showaddress",   L"Mostrar barra de endereço"},
        {L"settings.showstatus",    L"Mostrar barra de status"},
        {L"settings.autohidetoolbar", L"Mostrar a barra do visualizador só ao passar o cursor"},
        {L"settings.detachedtoolbar", L"Mostrar sempre a barra na janela separada"},
        {L"settings.hidefilelist", L"Ocultar só a lista de arquivos (ampliar a árvore)"},
        {L"settings.simplehidesidenav", L"No modo simples, ocultar também a fileira de botões pequenos ao ocultar a barra lateral"},
        {L"settings.simplehidesidenav.note", L"Leve o cursor ao topo da janela para mostrar a fileira sobre a imagem"},
        {L"settings.pagegauge",       L"Mostrar uma barra de páginas ao levar o cursor à parte inferior do visualizador"},
        {L"settings.pagegaugealways", L"Mostrar sempre a barra de páginas (sem cobrir a imagem)"},
        {L"settings.hidecursor",      L"Ocultar o cursor quando o mouse não se move sobre a imagem"},
        {L"settings.aisection", L"IA"},
        {L"settings.aiupscale", L"Melhorar com IA as imagens ampliadas"},
        {L"settings.aiupscale.note", L"“waifu2x”, uma IA de ampliação para mangá e ilustrações, redesenha a imagem com o dobro do tamanho, com linhas e texto nítidos, e remove o ruído JPEG. Roda na GPU deste PC e não envia imagens para lugar nenhum. Os arquivos originais não são alterados. Só afeta imagens exibidas maiores que o original"},
        {L"status.ainotavailable", L"A melhoria com IA não está disponível neste PC"},
        {L"settings.starrating", L"Usar avaliação com estrelas (1–5)"},
        {L"settings.starrating.note", L"Quando ativado, clique nas estrelas da barra para avaliar livros e imagens de 1 a 5. Os itens avaliados são agrupados por estrelas na tela ★"},
        {L"settings.action",        L"Ação"},
        {L"settings.key",           L"Tecla"},
        {L"settings.addkey",        L"Adicionar entrada..."},
        {L"settings.removekey",     L"Remover entrada"},
        {L"settings.resetkeys",     L"Restaurar atalhos"},
        {L"settings.resetall",      L"Restaurar tudo"},
        {L"settings.ok",            L"OK"},
        {L"settings.cancel",        L"Cancelar"},
        {L"settings.resetconfirm",  L"Restaurar todas as configurações?"},
        {L"settings.keycapture",    L"Entrada de tecla"},
        {L"settings.keyprompt",     L"Pressione uma tecla ou botão do mouse, ou gire a roda.\n\nClique duplo e Ctrl / Shift / Alt + clique\nesquerdo/direito devem ser feitos nesta janela."},
        {L"input.left", L"Clique esquerdo"},
        {L"input.right", L"Clique direito"},
        {L"input.middle", L"Botão do meio"},
        {L"input.x1", L"Botão voltar"},
        {L"input.x2", L"Botão avançar"},
        {L"input.wheel_up", L"Roda para cima"},
        {L"input.wheel_down", L"Roda para baixo"},
        {L"input.tilt_left", L"Inclinar à esquerda"},
        {L"input.tilt_right", L"Inclinar à direita"},
        {L"input.mid_wheel_up", L"Botão do meio + roda para cima"},
        {L"input.mid_wheel_down", L"Botão do meio + roda para baixo"},
        {L"input.dblclick", L"Clique duplo"},
        {L"input.gesture", L"Gesto"},
        {L"gesture.none", L"(nenhum)"},
        {L"settings.keyprompt.gesture", L"Arraste com o botão direito para atribuir um gesto do mouse."},
        {L"kb.zoom_in_smooth", L"Ampliar suavemente"},
        {L"kb.zoom_out_smooth", L"Reduzir suavemente"},
        {L"settings.keyconflict", L"Esta entrada já está atribuída à ação acima. Reatribuir?"},
        // Diálogo de ajuda
        {L"help.title",         L"Ajuda - Como usar o karikari"},
        {L"help.tab.basic",     L"Básico"},
        {L"help.tab.view",      L"Modo de exibição"},
        {L"help.tab.tree",      L"Árvore"},
        {L"help.tab.file",      L"Operações de arquivo"},
        {L"help.tab.settings",  L"Configurações"},
        {L"help.tab.about",     L"Sobre"},
        {L"help.version",       L"Versão 1.0.0"},
        {L"help.subtitle",      L"Visualizador de imagens, vídeos e arquivos"},
        {L"help.authorlabel",   L"Autor:"},
        {L"help.authorname",    L"shimao"},
        {L"help.desclabel",     L"Descrição:"},
        {L"help.desc1",         L"Navegue por arquivos ZIP/RAR/7z diretamente. Suporta visualização dupla e reprodução de vídeo."},
        {L"help.desc2",         L""},
        {L"help.close",         L"Fechar"},
        {L"help.checkupdate",    L"Verificar atualizações"},
        {L"help.update.checking", L"Verificando..."},
        {L"help.update.latest",  L"Você está usando a versão mais recente"},
        {L"help.update.available", L"v%s disponível"},
        {L"update.popup", L"Uma nova versão %s está disponível.\nAbrir a página de download?"},
        {L"help.update.error",   L"Não foi possível verificar"},
        {L"help.update.download", L"Baixar"},
        {L"help.text.basic",
            L"■ Visualizar imagens\r\n"
            L"  ・Selecione uma pasta ou arquivo compactado na árvore ou lista de arquivos à esquerda\r\n"
            L"  ・Use as teclas ← → ou a roda do mouse para virar páginas\r\n"
            L"  ・Pressione Home / End para ir à primeira ou última página\r\n"
            L"  ・“{settings.clickzones}” vem ativado por padrão (alterne com o botão do cursor na barra do visualizador). A imagem é dividida em 13 áreas, cada uma com sua ação\r\n"
            L"  ・Ative “{settings.zonemore}” na aba “{settings.tab.click}” para dividir as linhas de cima e de baixo em 7 e as colunas esquerda e direita em cima / meio / baixo, com 20 áreas nas bordas (as áreas novas começam como “{settings.zone.none}”). As áreas novas deixadas como “{settings.zone.none}” passam a fazer parte do botão do meio vizinho\r\n"
            L"  ・“Tamanho das áreas de clique” na aba “{settings.tab.click}” estreita de uma vez as áreas esquerda/direita e superior/inferior (de 5 a 25%; 19 é o padrão; o desenho ao lado mostra o tamanho)\r\n"
            L"  ・Padrão: esquerda/direita viram a página (esquerda = próxima), os cantos superior esquerdo/direito vão para a última/primeira página, os centros de cima/baixo trocam para o arquivo compactado ou pasta anterior/seguinte, as áreas internas de cima executam “{kb.image_only}” e sobem para a pasta pai, e a linha de baixo abre a estante, o histórico, a lista de miniaturas e as estrelas\r\n"
            L"  ・Ativar “{settings.reversepage}” inverte esquerda e direita para as páginas e para a primeira/última página\r\n"
            L"  ・Você pode mudar a ação de cada área fora do centro na aba “{settings.tab.click}” das configurações (o clique duplo no centro alterna a tela cheia)\r\n"
            L"  ・As teclas desta ajuda são as padrão. Altere-as nas configurações, em \"{settings.tab.shortcuts}\"\r\n"
            L"\r\n"
            L"■ Abrir arquivos compactados\r\n"
            L"  ・Suporta arquivos ZIP, 7z, RAR, TAR (incluindo tar.gz e similares), CBZ, CBR, CB7, CBT e LZH\r\n"
            L"  ・Arquivos PDF e EPUB de imagens abrem como um livro, assim como os arquivos compactados\r\n"
            L"  ・Com um arquivo compactado aberto, use ↑ ↓ para ir ao anterior ou próximo da mesma pasta\r\n"
            L"  ・Ao ver uma pasta em tela cheia, ↑ ↓ passa para a pasta anterior ou próxima\r\n"
            L"\r\n"
            L"■ Reproduzir vídeo e áudio\r\n"
            L"  ・Pressione Espaço para alternar reprodução/pausa\r\n"
            L"  ・Pressione o botão \"A\" na barra de reprodução para ativar/desativar reprodução automática\r\n"
            L"  ・O botão de repetição da barra de reprodução alterna entre não repetir, repetir este arquivo e continuar com o próximo vídeo ou áudio da mesma pasta ou arquivo compactado. Com “{settings.wrap}” ativado, depois do último volta ao primeiro\r\n"
            L"\r\n"
            L"■ Miniaturas do arquivo\r\n"
            L"  ・Ao abrir um arquivo compactado, as imagens aparecem primeiro como miniaturas à direita. Clique em uma para mostrar a página\r\n"
            L"  ・Enquanto vê uma página, pressione \"{kb.nav_up}\" (Alt+↑) para voltar às miniaturas\r\n"
            L"  ・Gire a roda enquanto a pressiona, ou use Ctrl+roda, para mudar o tamanho das miniaturas\r\n"
            L"  ・Um botão na barra do visualizador alterna \"{settings.archivelist}\"\r\n"
            L"\r\n"
            L"■ Gestos do mouse\r\n"
            L"  ・Sobre o visualizador e a lista de miniaturas à direita, segure o botão direito, mova e solte\r\n"
            L"  ・← {kb.nav_back}　→ {kb.nav_forward}　↑ {kb.prev_archive}　↓ {kb.next_archive}　↑↓ {kb.nav_up}　↓← {kb.last_page}　↓→ {kb.first_page}\r\n"
            L"  ・Pressione Esc ou clique com o botão esquerdo durante o desenho para cancelar\r\n"
            L"  ・Na aba \"{settings.tab.gesture}\" das configurações, você pode mudar os gestos ou desenhar também com o botão esquerdo\r\n"},
        {L"help.text.view",
            L"■ Visualização em página dupla\r\n"
            L"  ・No modo automático, imagens em retrato são mostradas em página dupla, paisagem sozinhas\r\n"
            L"  ・Pressione 1 para Única, 2 para Dupla, 3 para Automático\r\n"
            L"  ・{kb.binding} (B): {kb.bind_ltr} / {kb.bind_rtl}\r\n"
            L"\r\n"
            L"■ Zoom (Ampliar / Reduzir)\r\n"
            L"  ・Segure Ctrl e use a roda do mouse para zoom suave\r\n"
            L"  ・Também é possível dar zoom suave girando a roda enquanto a pressiona\r\n"
            L"  ・Ctrl+0 redefine o zoom para 100%. Para ver o tamanho real, use \"{kb.original}\"\r\n"
            L"  ・O botão de cadeado ao lado do zoom ativa ou desativa \"{settings.keepzoom}\" (clicar com o botão direito no zoom faz o mesmo)\r\n"
            L"\r\n"
            L"■ Rotação\r\n"
            L"  ・Gire imagens com o botão da barra de ferramentas ou Ctrl+R\r\n"
            L"  ・A rotação é mantida ao mudar de página dentro do mesmo livro ou pasta (desative em “{settings.keeprotation}” nas configurações). Não é possível girar enquanto duas páginas são exibidas\r\n"
            L"\r\n"
            L"■ Tela cheia\r\n"
            L"  ・Pressione F11 para alternar tela cheia\r\n"
            L"  ・Pressione Esc para voltar à visualização normal\r\n"
            L"  ・{menu.simple_mode} (X): oculta as barras e mantém só a barra lateral\r\n"
            L"  ・O botão à direita da barra de navegação, em forma de janela com um painel inferior, oculta só a lista de arquivos e amplia a árvore até embaixo. Pressione de novo para trazê-la de volta. Você ainda pode virar as páginas\r\n"
            L"  ・O botão ao lado, em forma de janela com um painel superior, oculta só a barra do visualizador. Pressione de novo para trazê-la de volta\r\n"
            L"  ・O clique duplo também alterna a tela cheia (nas áreas com uma ação atribuída, executa essa ação; por padrão só o centro alterna a tela cheia)\r\n"
            L"\r\n"
            L"■ Barras\r\n"
            L"  ・Em \"{settings.display}\" nas configurações, você pode ocultar a barra de endereço e a barra de status\r\n"
            L"  ・A barra de endereço (onde você pode digitar um caminho para ir até ele) fica oculta no início. Ative “{settings.showaddress}” para mostrá-la\r\n"
            L"  ・Ative ali \"{settings.autohidetoolbar}\" para mostrar a barra só com o cursor no topo do painel direito; a imagem ocupa todo o painel\r\n"
            L"\r\n"
            L"■ Indicador de páginas\r\n"
            L"  ・Leve o cursor à parte de baixo do visualizador para mostrar o indicador. Clique ou arraste para ir a uma página; aparecem uma miniatura e o número da página\r\n"
            L"  ・Desative em “{settings.pagegauge}” na aba “{settings.display}” das configurações\r\n"
            L"  ・Ative “{settings.pagegaugealways}” para manter abaixo da imagem uma barra fina com o número da página. A imagem é ajustada acima dela, sem sobreposição. Não aparece com vídeos nem quando há só uma imagem\r\n"
            L"\r\n"
            L"■ Ocultar o cursor\r\n"
            L"  ・Se o mouse ficar 3 segundos parado sobre a imagem, o cursor e a indicação da área de clique desaparecem. Voltam ao movê-lo. Os cliques e a roda continuam funcionando enquanto ele está oculto\r\n"
            L"  ・Desative em “{settings.hidecursor}” na aba “{settings.display}” das configurações\r\n"
            L"\r\n"
            L"■ Toque\r\n"
            L"  ・Faça pinça para dar zoom, deslize para o lado para a página anterior/próxima e arraste para mover uma imagem ampliada\r\n"
            L"\r\n"
            L"■ Virar página automaticamente\r\n"
            L"  ・Inicie ou pare com o botão de reproduzir da barra do visualizador ou com a tecla A. Clique com o botão direito no botão para escolher o intervalo (de 1 a 60 segundos)\r\n"
            L"  ・Ative “Aleatório” no menu para mostrar a cada vez uma página aleatória da pasta ou do arquivo atual (pode repetir e não para). Ao virar páginas manualmente, a ordem normal é mantida\r\n"
            L"  ・Se você virar uma página, continua e a espera recomeça. No fim de um livro, segue “{settings.wrap}” (para se estiver desativado)\r\n"
            L"  ・Espera em páginas de vídeo e áudio e enquanto uma lista de miniaturas é exibida\r\n"
            L"\r\n"
            L"■ {corr.title}\r\n"
            L"  ・Pressione E, ou “{settings.correction.open}” em “{corr.title}”, na aba “{settings.display}” das configurações, para abrir a janela. É possível virar páginas com ela aberta, e as mudanças aparecem na hora. Os arquivos originais não são alterados\r\n"
            L"  ・Escolha a “{corr.preset}” mais próxima e ajuste com os controles. Clique com o botão direito em um controle para voltar ao valor inicial. “{corr.save}” guarda seus próprios ajustes\r\n"
            L"  ・Shift+E liga e desliga a correção. Com “{corr.own}”, os valores desse livro são lembrados à parte\r\n"
            L"  ・O botão da barra fica oculto no início (mostre-o editando a barra). Vídeos e miniaturas não são afetados\r\n"
            L"\r\n"
            L"■ {settings.aiupscale}\r\n"
            L"  ・A IA é a “waifu2x”. Treinada com muitas ilustrações, ela redesenha a imagem com o dobro da largura e da altura, deixa nítidos linhas e textos borrados e remove o ruído JPEG. É feita para mangá e ilustrações; fotos podem perder textura fina\r\n"
            L"  ・Só afeta imagens exibidas maiores que o original. Para imagens pequenas, ative “{settings.enlarge}” ou amplie com o zoom. Imagens maiores que a tela são exibidas reduzidas, por isso não mudam\r\n"
            L"  ・A imagem normal aparece primeiro e é trocada quando o resultado fica pronto. Roda na GPU deste PC, e nada é enviado pela internet. É necessária uma GPU compatível com Vulkan. Os arquivos originais não são alterados\r\n"
            L"  ・Não afeta PDFs, vídeos, imagens animadas, imagens com transparência nem imagens com mais de cerca de 4,2 megapixels. Atribua uma tecla em “{settings.tab.shortcuts}”, nas configurações, para comparar\r\n"
            L"\r\n"
            L"■ Separar / devolver o visualizador\r\n"
            L"  ・O botão na ponta direita da barra do visualizador separa o visualizador em uma janela própria. Ao fechar essa janela, ele volta. Nessa janela, a barra só aparece ao levar o cursor ao topo. Ative “{settings.detachedtoolbar}” na aba “{settings.display}” das configurações para mantê-la visível (exceto em vídeos e em tela cheia)\r\n"},
        {L"help.text.tree",
            L"■ Quatro modos\r\n"
            L"  ・Modo normal: Mostra favoritos, pastas frequentes e unidades\r\n"
            L"  ・Modo estante: Mostra apenas os arquivos e pastas que você registrou\r\n"
            L"    Você pode criar estantes para organizá-los\r\n"
            L"  ・Modo histórico: Lista os compactados, vídeos e áudios abertos, mais recentes primeiro\r\n"
            L"  ・Modo ★: Mostra os itens avaliados, agrupados por estrelas\r\n"
            L"  ・No modo simples, os botões pequenos acima da árvore alternam modos, abrem as configurações e podem mostrar a barra do visualizador\r\n"
            L"  ・No modo simples com a barra lateral oculta, a fileira de botões pequenos também pode ser ocultada (configurações). Ela aparece ao levar o cursor ao topo da janela\r\n"
            L"  ・⤒ {ui.treetop}　○ {ui.treereveal}　⤓ {ui.treebottom}\r\n"
            L"\r\n"
            L"■ Favoritos\r\n"
            L"  ・Clique com o botão direito em uma pasta ou compactado e selecione \"{ctx.addfav}\"\r\n"
            L"  ・Para remover, clique direito e \"{ctx.removefav}\" (o arquivo não é excluído)\r\n"
            L"\r\n"
            L"■ Estante\r\n"
            L"  ・Clique direito e \"{ctx.addshelf}\" para adicionar a uma estante\r\n"
            L"  ・Clique direito em uma pasta e \"{ctx.shelfascat}\" para adicionar\r\n"
            L"    de uma vez as pastas, compactados e imagens que ela contém\r\n"
            L"  ・Uma estante criada assim acompanha a pasta: se o conteúdo mudar, ela é atualizada na próxima vez que for exibida\r\n"
            L"\r\n"
            L"■ Avaliação com estrelas (1–5)\r\n"
            L"  ・Passe o cursor sobre as cinco estrelas da barra do visualizador e clique para avaliar o livro ou a imagem que você está vendo. Clique no mesmo número para remover (também com Ctrl+1 a 5 ou clique direito, “{ctx.rate}”)\r\n"
            L"  ・O botão ★ da barra de navegação mostra a tela ★: como a estante, com uma prateleira para cada número de estrelas. Clique em um item para abri-lo no local original. Em um arquivo compactado ou PDF, o arquivo inteiro é avaliado\r\n"
            L"  ・Desative em “{settings.starrating}” na aba “{settings.display}” das configurações. As avaliações são mantidas\r\n"
            L"\r\n"
            L"■ NAS e outros PCs (rede)\r\n"
            L"  ・Abra “{tree.network}”, abaixo das unidades na árvore, para listar os NAS e PCs da sua rede (pode levar cerca de 30 segundos para encontrar todos)\r\n"
            L"  ・Se o seu não aparecer, clique em “{net.add}” e digite o nome ou o endereço IP. Para remover, clique com o botão direito e escolha “{net.remove}”\r\n"
            L"  ・Se for preciso uma senha, o Windows a pedirá. Ela não é salva nas configurações do karikari\r\n"
            L"  ・Se aparecer “{net.offline}”, recolha o item e expanda-o novamente para tentar de novo\r\n"
            L"\r\n"
            L"■ Filtrar a árvore\r\n"
            L"  ・Digite na caixa da linha do cabeçalho para manter só os itens cujo nome contém o texto\r\n"
            L"  ・Modo normal: Procura dentro das pastas abertas (não dentro das fechadas)\r\n"
            L"  ・Modo estante: Procura em todas as suas estantes e nos livros delas\r\n"
            L"  ・Os resultados aparecem em negrito. Esvazie a caixa para voltar\r\n"
            L"  ・Ao trocar de modo, a caixa é esvaziada\r\n"},
        {L"help.text.file",
            L"■ Lista de arquivos\r\n"
            L"  ・Use os botões superiores para alternar entre lista e grade (miniaturas)\r\n"
            L"  ・Na grade, use Ctrl+roda, ou gire a roda enquanto a pressiona, para mudar o tamanho das miniaturas\r\n"
            L"  ・{nav.hover} (P): aparece ao passar o mouse sobre uma imagem ou um compactado\r\n"
            L"\r\n"
            L"■ Renomear\r\n"
            L"  ・Selecione um arquivo ou pasta e pressione F2 para editar o nome\r\n"
            L"\r\n"
            L"■ Excluir arquivos\r\n"
            L"  ・Pressione Delete ou use o menu de contexto para excluir\r\n"
            L"  ・Os arquivos excluídos vão para a Lixeira. Onde ela não está disponível (rede etc.),\r\n"
            L"    é pedida confirmação antes da exclusão definitiva\r\n"
            L"\r\n"
            L"■ Filtrar arquivos\r\n"
            L"  ・Digite no campo acima da lista de arquivos\r\n"
            L"    para mostrar apenas os arquivos correspondentes\r\n"
            L"\r\n"
            L"■ Pesquisar em subpastas (filtro profundo)\r\n"
            L"  ・Pressione o botão de lupa à direita da caixa de filtro da árvore (Ctrl+Shift+F) para que a caixa pesquise em profundidade. Pressione de novo para voltar\r\n"
            L"  ・Digite parte de um nome e pressione Enter para percorrer todas as pastas abaixo da pasta selecionada na árvore (não procura dentro dos compactados)\r\n"
            L"  ・A árvore mostra só o caminho até essa pasta e as pastas, compactados, imagens e vídeos cujo nome corresponde, em negrito\r\n"
            L"  ・Clique em uma linha para abrir como na árvore normal (uma imagem abre a pasta e é mostrada)\r\n"
            L"  ・Clique com o botão direito em uma pasta e escolha “Pesquisar nesta pasta…” para pesquisar a partir dela\r\n"
            L"  ・Palavras separadas por espaços precisam estar todas no nome. Esc para; esvaziar a caixa traz a árvore de volta\r\n"},
        {L"help.text.settings",
            L"  ・O idioma e o tema ({settings.theme.light} / {settings.theme.dark}) mudam ao serem escolhidos\r\n"
            L"    e são salvos ao pressionar \"{settings.ok}\"\r\n"
            L"  ・As demais configurações são aplicadas ao pressionar \"{settings.ok}\"\r\n"
            L"\r\n"
            L"■ Alterar atalhos de teclado\r\n"
            L"  ・Personalize todas as teclas na aba \"{settings.tab.shortcuts}\" das configurações\r\n"
            L"  ・Você pode atribuir várias teclas a uma mesma ação\r\n"
            L"  ・Também é possível atribuir botões do mouse, roda, F13-F24 e teclas de mídia\r\n"
            L"\r\n"
            L"■ Mudar os gestos do mouse\r\n"
            L"  ・Adicione, edite e remova gestos na aba \"{settings.tab.gesture}\". Desenhe-os ou use os botões de seta\r\n"
            L"  ・Também é possível escolher o botão (direito ou esquerdo), se o traço aparece e a sua cor\r\n"
            L"  ・O menu do botão direito no painel direito (visualizador e lista) vem desativado. Você pode ativá-lo nesta aba\r\n"
            L"\r\n"
            L"■ Escolher e reorganizar os botões das barras\r\n"
            L"  ・Pressione “{toolbar.edit}” em “{settings.toolbarbuttons}”, na aba “{settings.display}”. As configurações são salvas e fechadas, e a edição começa\r\n"
            L"  ・Arraste os botões para movê-los. Clique com o botão direito em uma barra para mostrar ou ocultar botões (“{toolbar.reset}” também fica ali)\r\n"
            L"  ・Ao terminar, pressione “{toolbar.done}” ou a tecla Esc\r\n"},
    };
}

static void LoadFr()
{
    g_strings = {
        {L"tree.desktop",    L"Bureau"},
        {L"tree.downloads",  L"Téléchargements"},
        {L"tree.documents",  L"Documents"},
        {L"tree.pictures",   L"Images"},
        {L"tree.videos",     L"Vidéos"},
        {L"tree.music",      L"Musique"},
        {L"tree.localdisk",  L"Disque local"},
        {L"tree.network", L"Réseau"},
        {L"net.searching", L"Recherche…"},
        {L"net.none", L"Rien trouvé"},
        {L"net.add", L"Ajouter un NAS ou un dossier partagé…"},
        {L"net.rescan", L"Rechercher à nouveau"},
        {L"net.remove", L"Retirer de la liste"},
        {L"net.addtitle", L"Ajouter un NAS ou un dossier partagé"},
        {L"net.prompt", L"Nom ou adresse IP du NAS (ex. 192.168.1.10)"},
        {L"net.badname", L"Ce nom ne peut pas être utilisé"},
        {L"net.offline", L"Connexion impossible"},
        {L"net.denied", L"Accès refusé"},
        {L"list.name",       L"Nom"},
        {L"list.size",       L"Taille"},
        {L"list.type",       L"Type"},
        {L"list.date",       L"Date de modification"},
        {L"list.filter",     L"Filtre"},
        {L"type.folder",     L"Dossier"},
        {L"type.file",       L"Fichier"},
        {L"type.jpeg",       L"Image JPEG"},
        {L"type.png",        L"Image PNG"},
        {L"type.svg",        L"Image SVG"},
        {L"type.psd",        L"Image PSD"},
        {L"type.gif",        L"Image GIF"},
        {L"type.bmp",        L"Image BMP"},
        {L"type.webp",       L"Image WebP"},
        {L"type.avif",       L"Image AVIF"},
        {L"type.tiff",       L"Image TIFF"},
        {L"type.ico",        L"Icône"},
        {L"type.zip",        L"Archive ZIP"},
        {L"type.7z",         L"Archive 7z"},
        {L"type.rar",        L"Archive RAR"},
        {L"type.lzh",        L"Archive LZH"},
        {L"type.pdf",        L"Document PDF"},
        {L"type.epub",       L"Livre numérique EPUB"},
        {L"ctx.fullscreen",      L"Plein écran"},
        {L"ctx.copyimage",       L"Copier l'image"},
        {L"ctx.copypath",        L"Copier le chemin"},
        {L"ctx.copyparentpath",  L"Copier le chemin du dossier parent"},
        {L"ctx.openassoc",       L"Ouvrir avec l'app par défaut"},
        {L"ctx.explorer",        L"Afficher dans l'Explorateur"},
        {L"ctx.addfav",          L"Ajouter aux favoris"},
        {L"ctx.removefav",       L"Retirer des favoris"},
        {L"ctx.removehistory",   L"Retirer de l'historique"},
        {L"ui.stars",          L"Favoris étoilés"},
        {L"settings.toolbarbuttons", L"Changer les boutons en haut de l’écran"},
        {L"toolbar.edit", L"Changer..."},
        {L"corr.title", L"Correction d’image"},
        {L"corr.on", L"Appliquer la correction"},
        {L"corr.own", L"Réglages propres à ce livre"},
        {L"corr.preset", L"Préréglage"},
        {L"corr.preset.custom", L"(Manuel)"},
        {L"corr.preset.none", L"Aucune correction"},
        {L"corr.preset.line", L"Renforcer les traits pâles"},
        {L"corr.preset.yellow", L"Livre jauni"},
        {L"corr.preset.dark", L"Numérisation sombre"},
        {L"corr.preset.night", L"Lecture de nuit"},
        {L"corr.save", L"Enregistrer..."},
        {L"corr.savename", L"Nom du préréglage"},
        {L"corr.delete", L"Supprimer"},
        {L"corr.tab.basic", L"Base"},
        {L"corr.tab.color", L"Couleur"},
        {L"corr.tab.tone", L"Tons"},
        {L"corr.tab.edge", L"Contours"},
        {L"corr.auto", L"Automatique"},
        {L"corr.brightness", L"Luminosité"},
        {L"corr.contrast", L"Contraste"},
        {L"corr.sharpen", L"Netteté"},
        {L"corr.gray", L"Noir et blanc"},
        {L"corr.tone", L"Couleur"},
        {L"corr.tone.color", L"D’origine"},
        {L"corr.tone.gray", L"Noir et blanc"},
        {L"corr.tone.sepia", L"Sépia"},
        {L"corr.paper", L"Enlever le jaunissement"},
        {L"corr.temperature", L"Température"},
        {L"corr.saturation", L"Saturation"},
        {L"corr.invert", L"Inverser clair et sombre"},
        {L"corr.gamma", L"Gamma"},
        {L"corr.inblack", L"Noir d’entrée"},
        {L"corr.inwhite", L"Blanc d’entrée"},
        {L"corr.outblack", L"Noir de sortie"},
        {L"corr.outwhite", L"Blanc de sortie"},
        {L"corr.curve", L"Courbe de tons"},
        {L"corr.ch.all", L"Tout"},
        {L"corr.ch.red", L"Rouge"},
        {L"corr.ch.green", L"Vert"},
        {L"corr.ch.blue", L"Bleu"},
        {L"corr.curvereset", L"Réinitialiser la courbe"},
        {L"corr.curvenote", L"Cliquez sur la ligne pour ajouter un point, faites-le glisser pour le déplacer. Clic droit sur un point pour le supprimer. La forme grise montre la répartition des luminosités de la page affichée"},
        {L"corr.radius", L"Rayon"},
        {L"corr.threshold", L"Seuil"},
        {L"corr.blur", L"Flou"},
        {L"corr.compare", L"Maintenir pour voir l’original"},
        {L"corr.reset", L"Réinitialiser"},
        {L"corr.close", L"Fermer"},
        {L"settings.correction.open", L"Ouvrir..."},
        {L"kb.correction", L"Fenêtre de correction d’image"},
        {L"kb.correction_toggle", L"Activer/désactiver la correction d’image"},
        {L"settings.toolbarbuttons.note", L"Masquez les boutons inutiles ou changez leur ordre. Cette fenêtre se ferme (vos réglages sont enregistrés) et les instructions s’affichent à l’écran"},
        {L"settings.correction.note", L"Rend plus lisibles les traits pâles, les pages jaunies et les numérisations sombres. Les fichiers d’origine ne sont pas modifiés"},
        {L"toolbar.help.title", L"Modification des boutons"},
        {L"toolbar.help", L"• Déplacer : glissez un bouton avec le bouton gauche (d’un côté ou de l’autre)\n• Masquer / afficher : clic droit sur la barre, puis cochez ou décochez\n• Tout annuler : « Rétablir les boutons par défaut » dans le menu du clic droit\n\nUne fois terminé, appuyez sur le bouton ci-dessous ou sur Échap"},
        {L"toolbar.done", L"Terminer"},
        {L"toolbar.zoomnumber", L"Pourcentage de zoom"},
        {L"toolbar.pagenumber", L"Numéro de page"},
        {L"toolbar.reset", L"Rétablir les boutons par défaut"},
        {L"toolbar.arrangetip", L"Glissez pour réorganiser, clic droit pour afficher ou masquer (Échap pour terminer)"},
        {L"viewer.detach",     L"Détacher la visionneuse dans sa propre fenêtre"},
        {L"viewer.attach",     L"Remettre la visionneuse dans la fenêtre principale"},
        {L"ctx.removestar",    L"Retirer l'étoile"},
        {L"stars.unrated", L"Non notés"},
        {L"ctx.rate", L"Noter"},
        {L"ctx.rateclear", L"Effacer la note"},
        {L"status.ratingRemoved", L"Note effacée"},
        {L"stars.empty",       L"Aucun élément (notez avec les étoiles au-dessus de la visionneuse)"},
        {L"history.empty",     L"Pas encore d’historique"},
        {L"dlg.starsclear",    L"Retirer toutes les étoiles ?"},
        {L"ctx.removemissingstars", L"Retirer les étoiles introuvables (%d)"},
        {L"dlg.removemissingstars", L"Retirer %d étoiles dont les fichiers sont introuvables ?"},
        {L"shelf.empty",         L"Cette étagère n'a pas encore de livres"},
        {L"shelf.books",         L"%d livres"},
        {L"folder.empty",        L"Ce dossier est vide"},
        {L"shelf.none",          L"Aucune étagère pour l'instant"},
        {L"ctx.rename",          L"Renommer"},
        {L"ctx.delete",          L"Supprimer"},
        {L"ctx.properties",      L"Propriétés"},
        {L"open.media", L"Images, archives, vidéo et audio"},
        {L"open.all", L"Tous les fichiers"},
        {L"dlg.confirm",    L"Confirmer"},
        {L"dlg.delete",     L"Supprimer « %s » ?"},
        {L"dlg.settings",   L"Paramètres"},
        {L"status.cantplay",     L"Lecture impossible (placez libmpv-2.dll)"},
        {L"status.cantopen",     L"Impossible d'ouvrir l'archive (7z.dll introuvable)"},
        {L"notice.extract",      L"Veuillez extraire tout le fichier zip avant de lancer karikari.\n\nS'il est lancé depuis le zip, les fichiers nécessaires ne peuvent pas être chargés, les archives et les vidéos ne s'ouvrent pas et les paramètres ne sont pas conservés."},
        {L"notice.missing",      L"Un fichier nécessaire n'a pas pu être chargé, les archives ne peuvent pas être ouvertes.\nPlacez-le dans le même dossier que karikari.exe."},
        {L"status.loading",      L"Chargement..."},
        {L"status.loadfailed", L"Impossible de charger l’image (corrompue ou non prise en charge)"},
        {L"status.encrypted", L"Les archives protégées par mot de passe ne sont pas prises en charge"},
        {L"status.nofiles", L"Aucun fichier à afficher"},
        {L"status.notfound", L"Fichier introuvable"},
        {L"viewer.zone.prevpage", L"Page précédente"},
        {L"viewer.zone.nextpage", L"Page suivante"},
        {L"viewer.zone.prevbook", L"Archive précédente"},
        {L"viewer.zone.nextbook", L"Archive suivante"},
        {L"viewer.zone.prevfolder", L"Dossier précédent"},
        {L"viewer.zone.nextfolder", L"Dossier suivant"},
        {L"status.nospace", L"Espace disque insuffisant pour ouvrir l’archive intérieure"},
        {L"nav.history",    L"Historique"},
        {L"nav.favorites",  L"Favoris"},
        {L"ui.folder",      L"Dossier"},
        {L"ui.treetop",     L"Aller en haut"},
        {L"ui.treebottom",  L"Aller en bas"},
        {L"ui.treereveal",  L"Afficher l'emplacement actuel"},
        {L"ui.address",     L" Adresse(A)"},
        {L"ui.bookshelf",   L"Bibliothèque"},
        {L"ui.history",     L"Historique"},
        {L"ui.settings",    L"Paramètres"},
        {L"ui.help",        L"Aide"},
        {L"nav.back",       L"Retour"},
        {L"nav.forward",    L"Avancer"},
        {L"nav.up",         L"Monter"},
        {L"nav.simple_viewertb", L"Afficher la barre de la visionneuse (mode simple)"},
        {L"nav.refresh",    L"Actualiser"},
        {L"nav.list",       L"Vue en liste"},
        {L"nav.grid",       L"Vue en grille"},
        {L"nav.hover",      L"Aperçu"},
        {L"nav.toggle_bars", L"Masquer les barres"},
        {L"nav.toggle_sidebar", L"Masquer la barre latérale"},
        {L"nav.toggle_viewertb", L"Masquer la barre de la visionneuse"},
        {L"nav.toggle_navbar", L"Masquer la barre de navigation"},
        {L"nav.toggle_addressbar", L"Afficher/masquer la barre d’adresse"},
        {L"menu.open",        L"Ouvrir..."},
        {L"menu.open_folder", L"Ouvrir le dossier..."},
        {L"menu.simple_mode", L"Mode simple"},
        {L"kb.fit_window",  L"Ajuster à la fenêtre"},
        {L"kb.fit_width",   L"Ajuster à la largeur"},
        {L"kb.fit_height",  L"Ajuster à la hauteur"},
        {L"kb.original",    L"Taille originale"},
        {L"kb.zoom_in",     L"Agrandir"},
        {L"kb.zoom_out",    L"Réduire"},
        {L"kb.view_auto",   L"Automatique"},
        {L"kb.view_single", L"Page unique"},
        {L"kb.view_spread", L"Double page"},
        {L"kb.binding",     L"Sens de reliure"},
        {L"kb.rotate",      L"Pivoter à droite"},
        {L"kb.prev_page",      L"Page précédente"},
        {L"kb.next_page",      L"Page suivante"},
        {L"kb.first_page",     L"Première page"},
        {L"kb.last_page",      L"Dernière page"},
        {L"kb.prev_archive",   L"Archive précédente"},
        {L"kb.next_archive",   L"Archive suivante"},
        {L"kb.nav_back",       L"Retour"},
        {L"kb.nav_forward",    L"Suivant"},
        {L"kb.nav_up",         L"Dossier parent"},
        {L"kb.open_item",      L"Ouvrir/Déplier"},
        {L"kb.fullscreen",     L"Plein écran"},
        {L"kb.zoom_reset",     L"Réinitialiser le zoom"},
        {L"kb.copy_image",     L"Copier l'image"},
        {L"kb.rotate_ccw",     L"Pivoter à gauche"},
        {L"kb.rename",         L"Renommer"},
        {L"kb.delete_file",    L"Supprimer le fichier"},
        {L"kb.play_pause",     L"Lecture/Pause"},
        {L"kb.refresh",        L"Actualiser"},
        {L"kb.help",           L"Aide"},
        {L"kb.escape",         L"Quitter plein écran"},
        {L"kb.bookshelf",      L"Basculer bibliothèque"},
        {L"kb.history",        L"Basculer historique"},
        {L"kb.stars",         L"Basculer les favoris étoilés"},
        {L"kb.keep_zoom",     L"Conserver le zoom"},
        {L"kb.simple_viewer_toolbar", L"Afficher la barre de la visionneuse (mode simple)"},
        {L"kb.list_view",      L"Vue liste"},
        {L"kb.grid_view",      L"Vue grille"},
        {L"kb.hover_preview",  L"Aperçu au survol"},
        {L"kb.settings",       L"Paramètres"},
        {L"kb.view_cycle",     L"Changer mode d'affichage"},
        {L"kb.image_only",    L"Image seule (mode simple + masquer la barre latérale)"},
        {L"kb.page_list",     L"Liste des miniatures"},
        {L"kb.search",     L"Filtre profond"},
        {L"ui.search",     L"Filtre profond (rechercher dans les sous-dossiers)"},
        {L"search.cue",     L"Chercher sous « %s »…"},
        {L"search.running",     L"Recherche…"},
        {L"search.count",     L"%d trouvés"},
        {L"search.limit",     L"%d trouvés (limite)"},
        {L"ctx.searchhere",     L"Rechercher dans ce dossier…"},
        {L"kb.slideshow",     L"Tourner les pages automatiquement"},
        {L"kb.detach_viewer",  L"Détacher / rattacher la visionneuse"},
        {L"kb.rate_1", L"Noter 1 étoile"},
        {L"kb.rate_2", L"Noter 2 étoiles"},
        {L"kb.rate_3", L"Noter 3 étoiles"},
        {L"kb.rate_4", L"Noter 4 étoiles"},
        {L"kb.rate_5", L"Noter 5 étoiles"},
        {L"kb.slideshow_shuffle",     L"Défilement automatique aléatoire"},
        {L"slideshow.shuffle",     L"Aléatoire"},
        {L"slideshow.interval",     L"Intervalle du défilement automatique"},
        {L"slideshow.seconds",     L"%d secondes"},
        {L"slideshow.second1",     L"%d seconde"},
        {L"slideshow.tip",     L"Clic droit pour choisir l'intervalle"},
        {L"kb.bind_ltr",       L"Reliure gauche"},
        {L"kb.bind_rtl",       L"Reliure droite"},
        {L"ctx.addshelf",       L"Ajouter à la bibliothèque"},
        {L"ctx.removeshelf",    L"Retirer de la bibliothèque"},
        {L"ctx.newshelf",       L"Créer une nouvelle étagère..."},
        {L"ctx.shelfascat",     L"Ajouter le dossier comme étagère"},
        {L"ctx.shelfname",      L"Créer une nouvelle étagère"},
        {L"ctx.shelfprompt",    L"Entrez le nom de l'étagère :"},
        {L"ctx.deleteshelf",    L"Supprimer cette étagère"},
        {L"sort.asc",           L"Croissant"},
        {L"sort.desc",          L"Décroissant"},
        {L"ui.clearall",        L"Tout supprimer"},
        {L"ui.renamethis",      L"Renommer"},
        {L"ui.filter",          L"Filtre..."},
        {L"edit.undo", L"Annuler"},
        {L"edit.cut", L"Couper"},
        {L"edit.copy", L"Copier"},
        {L"edit.paste", L"Coller"},
        {L"edit.delete", L"Supprimer"},
        {L"edit.selectall", L"Tout sélectionner"},
        {L"drive.network",      L"Lecteur réseau"},
        {L"drive.removable",    L"Disque amovible"},
        {L"drive.cdrom",        L"Lecteur CD/DVD"},
        {L"drive.local",        L"Disque local"},
        {L"media.repeat.off",   L"Répétition : non"},
        {L"media.repeat.one",   L"Répétition : ce fichier"},
        {L"media.repeat.next",  L"Répétition : enchaîner avec la vidéo ou l’audio suivant"},
        {L"media.autoplay",     L"Lecture automatique"},
        {L"media.speed",        L"Vitesse de lecture"},
        {L"media.volume",       L"Volume"},
        {L"dlg.bookshelfclear", L"Supprimer tous les enregistrements de la bibliothèque ?"},
        {L"dlg.shelfdelete", L"Supprimer cette étagère ? (Les fichiers ne sont pas supprimés.)"},
        {L"dlg.historyclear",   L"Effacer tout l'historique ?"},
        {L"group.today",        L"Aujourd'hui"},
        {L"group.yesterday",    L"Hier"},
        {L"group.thisweek",     L"Cette semaine"},
        {L"group.lastweek",     L"Semaine dernière"},
        {L"group.older",        L"Plus ancien"},
        // Boîte de dialogue des paramètres
        {L"settings.tab.general",   L"Général"},
        {L"settings.tab.shortcuts", L"Raccourcis"},
        {L"settings.nav",           L"Navigation"},
        {L"settings.wrap",          L"Boucler aux extrémités"},
        {L"settings.spreadfirst",   L"Première page seule en double page"},
        {L"settings.spreadfirst.note", L"En affichage double page, seule la première page (la couverture) est affichée seule"},
        {L"settings.reversepage",   L"Utiliser la droite pour la page suivante (boutons de page et clics gauche/droite à l'écran)"},
        {L"settings.clickzones",    L"Utiliser les clics sur l'image"},
        {L"settings.zonemore", L"Plus de zones (20 sur les bords)"},
        {L"settings.gesture",      L"Utiliser les gestes de la souris"},
        {L"settings.gesturetrail", L"Afficher le tracé du geste"},
        {L"settings.gesturecolor", L"Couleur du tracé"},
        {L"settings.gesturecolor.orange", L"Orange"},
        {L"settings.gesturecolor.green", L"Vert"},
        {L"settings.gesturecolor.cyan", L"Cyan"},
        {L"settings.gesturecolor.red", L"Rouge"},
        {L"settings.gesturecolor.yellow", L"Jaune"},
        {L"settings.gesturecolor.system", L"Couleur d'accentuation de Windows"},
        {L"settings.viewermenu", L"Afficher le menu contextuel dans le volet droit (visionneuse et liste)"},
        {L"settings.gesturebutton", L"Bouton du geste"},
        {L"settings.gesturebutton.right", L"Bouton droit"},
        {L"settings.gesturebutton.left", L"Bouton gauche (visionneuse seulement)"},
        {L"settings.gesturebutton.both", L"Droit et gauche (gauche dans la visionneuse)"},
        {L"settings.tab.gesture", L"Gestes de la souris"},
        {L"settings.tab.click", L"Clics sur l'écran"},
        {L"settings.zone.none", L"Aucune"},
        {L"settings.zone.help", L"L'image est divisée en zones ; choisissez l'action du clic gauche pour chaque zone hors du centre. Au centre, le double-clic bascule en plein écran et le glisser déplace l'image."},
        {L"settings.zone.edge", L"Taille des zones de clic (%). Une valeur plus petite rétrécit les zones gauche/droite et haut/bas et agrandit le centre, qui ne fait rien"},
        {L"settings.zone.prevbook", L"Archive / dossier précédent"},
        {L"settings.zone.nextbook", L"Archive / dossier suivant"},
        {L"settings.gesture.add", L"Ajouter"},
        {L"settings.gesture.edit", L"Modifier"},
        {L"settings.gesture.remove", L"Supprimer"},
        {L"settings.gesture.reset", L"Réinitialiser les gestes"},
        {L"settings.gesture.draw", L"Dessinez ici en glissant avec un bouton de la souris"},
        {L"settings.gesture.clear", L"Effacer"},
        {L"settings.gesture.title", L"Modifier le geste"},
        {L"settings.gesture.limit", L"4 traits au maximum. Impossible de répéter la même direction à la suite"},
        {L"settings.fileload",      L"Chargement"},
        {L"settings.recursive",     L"Afficher les sous-dossiers"},
        {L"settings.recursive.note", L"À l’ouverture d’un dossier, les images de ses sous-dossiers sont aussi listées"},
        {L"settings.media",         L"Médias"},
        {L"settings.autoplay",      L"Lecture automatique"},
        {L"settings.perf",          L"Performance"},
        {L"settings.memsection",    L"Mémoire"},
        {L"settings.cache",         L"Limite du cache"},
        {L"settings.cache.note", L"Limite de mémoire pour garder les images préchargées. Plus elle est grande, plus le retour aux pages précédentes est rapide"},
        {L"settings.thumbdisksection", L"Miniatures enregistrées"},
        {L"settings.thumbdisk",     L"Enregistrer les couvertures sur le disque (affichage plus rapide ensuite)"},
        {L"settings.thumbdiskmb",   L"Limite (Mo)"},
        {L"settings.thumbdiskused", L"Utilisé : %s"},
        {L"settings.thumbdiskclear",L"Supprimer les miniatures enregistrées"},
        {L"settings.thumbdisknote",  L"Au-delà de la limite, les moins récemment utilisées sont supprimées automatiquement."},
        {L"settings.thumbdiskclearconfirm", L"Supprimer toutes les miniatures enregistrées (%s) ?\n\nLes images et archives d’origine ne sont pas supprimées.\nLes miniatures seront recréées au prochain affichage (un peu plus lent cette fois-là)."},
        {L"settings.display",       L"Affichage"},
        {L"settings.uisection", L"Interface"},
        {L"settings.enlarge",       L"Agrandir les petites images en mode Ajuster à la fenêtre"},
        {L"settings.archivelist",   L"Afficher les miniatures à l’ouverture d’une archive"},
        {L"settings.keepzoom",      L"Conserver le zoom en changeant de page (la suivante s’affiche depuis le début de lecture)"},
        {L"settings.keeprotation",  L"Conserver la rotation dans le même livre ou dossier"},
        {L"settings.theme", L"Thème"},
        {L"settings.theme.light", L"Clair"},
        {L"settings.theme.dark", L"Sombre"},
        {L"settings.checkupdate", L"Rechercher les mises à jour au démarrage"},
        {L"settings.language", L"Langue"},
        {L"settings.updates", L"Mises à jour"},
        {L"notice.openfail", L"Impossible d’ouvrir le navigateur. Ouvrez cette page :"},
        {L"notice.copyurl", L"Copier l’URL"},
        {L"settings.threshold",     L"Portrait jusqu'à (larg./haut.)"},
        {L"settings.threshold.note", L"En affichage Auto, les pages dont largeur ÷ hauteur est inférieure ou égale à cette valeur sont considérées verticales et affichées côte à côte"},
        {L"settings.thumbsize",     L"Taille des vignettes"},
        {L"settings.thumbsize.note", L"Taille des images dans l’affichage en grille (liste des miniatures)"},
        {L"settings.previewsize",   L"Taille de l'aperçu"},
        {L"settings.previewsize.note", L"Quand l’aperçu est activé dans la barre de navigation, taille de l’aperçu affiché en survolant une image ou une archive dans l’arbre ou les listes"},
        {L"settings.fontsize",      L"Taille de police"},
        {L"settings.fontsize.note", L"Taille du texte à gauche et en bas : arbre, liste des fichiers, historique, barre d’état, etc."},
        {L"settings.navbarscale",      L"Taille des boutons de la barre de navigation (%)"},
        {L"settings.navbarscale.note", L"Taille des boutons de la rangée du haut (précédent, suivant, bibliothèque, paramètres, etc.). De 50 à 100 ; 100 est la taille d’origine"},
        {L"settings.showaddress",   L"Afficher la barre d’adresse"},
        {L"settings.showstatus",    L"Afficher la barre d’état"},
        {L"settings.autohidetoolbar", L"Afficher la barre de la visionneuse seulement au survol"},
        {L"settings.detachedtoolbar", L"Toujours afficher la barre dans la fenêtre détachée"},
        {L"settings.hidefilelist", L"Masquer seulement la liste de fichiers (agrandir l'arborescence)"},
        {L"settings.simplehidesidenav", L"En mode simple, masquer aussi la rangée de petits boutons quand la barre latérale est masquée"},
        {L"settings.simplehidesidenav.note", L"Amenez le curseur tout en haut de la fenêtre pour afficher la rangée sur l’image"},
        {L"settings.pagegauge",       L"Afficher une jauge de pages quand le curseur est en bas de la visionneuse"},
        {L"settings.pagegaugealways", L"Toujours afficher la jauge de pages (sans couvrir l'image)"},
        {L"settings.hidecursor",      L"Masquer le curseur quand la souris ne bouge pas sur l'image"},
        {L"settings.aisection", L"IA"},
        {L"settings.aiupscale", L"Améliorer par IA les images agrandies"},
        {L"settings.aiupscale.note", L"« waifu2x », une IA d'agrandissement pour mangas et illustrations, redessine l'image en taille double avec des traits et du texte nets et supprime le bruit JPEG. Elle s'exécute sur le GPU de ce PC et n'envoie aucune image. Les fichiers d'origine ne changent pas. Seules les images affichées plus grandes que l'original sont concernées"},
        {L"status.ainotavailable", L"L'amélioration par IA n'est pas disponible sur ce PC"},
        {L"settings.starrating", L"Utiliser les notes par étoiles (1 à 5)"},
        {L"settings.starrating.note", L"Une fois activé, cliquez sur les étoiles de la barre d’outils pour noter livres et images de 1 à 5. Les éléments notés sont classés par étoiles dans l’écran ★"},
        {L"settings.action",        L"Action"},
        {L"settings.key",           L"Touche"},
        {L"settings.addkey",        L"Ajouter une entrée..."},
        {L"settings.removekey",     L"Supprimer l'entrée"},
        {L"settings.resetkeys",     L"Réinitialiser les raccourcis"},
        {L"settings.resetall",      L"Tout réinitialiser"},
        {L"settings.ok",            L"OK"},
        {L"settings.cancel",        L"Annuler"},
        {L"settings.resetconfirm",  L"Réinitialiser tous les paramètres ?"},
        {L"settings.keycapture",    L"Saisie de touche"},
        {L"settings.keyprompt",     L"Appuyez sur une touche ou un bouton, ou tournez la molette.\n\nDouble-clic et Ctrl / Shift / Alt + clic\ngauche/droit : dans cette fenêtre."},
        {L"input.left", L"Clic gauche"},
        {L"input.right", L"Clic droit"},
        {L"input.middle", L"Bouton central"},
        {L"input.x1", L"Bouton Précédent"},
        {L"input.x2", L"Bouton Suivant"},
        {L"input.wheel_up", L"Molette haut"},
        {L"input.wheel_down", L"Molette bas"},
        {L"input.tilt_left", L"Inclinaison gauche"},
        {L"input.tilt_right", L"Inclinaison droite"},
        {L"input.mid_wheel_up", L"Bouton central + molette haut"},
        {L"input.mid_wheel_down", L"Bouton central + molette bas"},
        {L"input.dblclick", L"Double-clic"},
        {L"input.gesture", L"Geste"},
        {L"gesture.none", L"(aucun)"},
        {L"settings.keyprompt.gesture", L"Glissez avec le bouton droit pour attribuer un geste de la souris."},
        {L"kb.zoom_in_smooth", L"Zoom avant fluide"},
        {L"kb.zoom_out_smooth", L"Zoom arrière fluide"},
        {L"settings.keyconflict", L"Cette entrée est déjà attribuée à l’action ci-dessus. La réattribuer ?"},
        // Boîte de dialogue d'aide
        {L"help.title",         L"Aide - Comment utiliser karikari"},
        {L"help.tab.basic",     L"Bases"},
        {L"help.tab.view",      L"Mode d'affichage"},
        {L"help.tab.tree",      L"Arborescence"},
        {L"help.tab.file",      L"Opérations sur les fichiers"},
        {L"help.tab.settings",  L"Paramètres"},
        {L"help.tab.about",     L"À propos"},
        {L"help.version",       L"Version 1.0.0"},
        {L"help.subtitle",      L"Visionneuse d'images, vidéos et archives"},
        {L"help.authorlabel",   L"Auteur :"},
        {L"help.authorname",    L"shimao"},
        {L"help.desclabel",     L"Description :"},
        {L"help.desc1",         L"Parcourez les archives ZIP/RAR/7z directement. Prend en charge l'affichage double page et la lecture vidéo."},
        {L"help.desc2",         L""},
        {L"help.close",         L"Fermer"},
        {L"help.checkupdate",    L"Vérifier les mises à jour"},
        {L"help.update.checking", L"Vérification..."},
        {L"help.update.latest",  L"Vous utilisez la dernière version"},
        {L"help.update.available", L"v%s disponible"},
        {L"update.popup", L"Une nouvelle version %s est disponible.\nOuvrir la page de téléchargement ?"},
        {L"help.update.error",   L"Impossible de vérifier"},
        {L"help.update.download", L"Télécharger"},
        {L"help.text.basic",
            L"■ Visionner des images\r\n"
            L"  ・Sélectionnez un dossier ou une archive dans l'arborescence ou la liste de fichiers à gauche\r\n"
            L"  ・Utilisez les touches ← → ou la molette de la souris pour tourner les pages\r\n"
            L"  ・Appuyez sur Début / Fin pour aller à la première ou dernière page\r\n"
            L"  ・« {settings.clickzones} » est activé par défaut (basculez-le avec le bouton du curseur dans la barre de la visionneuse). L'image est divisée en 13 zones, chacune avec son action\r\n"
            L"  ・Activez « {settings.zonemore} » dans l'onglet « {settings.tab.click} » pour diviser les rangées du haut et du bas en 7 et les colonnes gauche et droite en haut / milieu / bas, soit 20 zones sur les bords (les zones ajoutées sont d’abord « {settings.zone.none} »). Les zones ajoutées laissées sur « {settings.zone.none} » font partie du bouton du milieu voisin\r\n"
            L"  ・« Taille des zones de clic » dans l’onglet « {settings.tab.click} » rétrécit à la fois les zones gauche/droite et haut/bas (de 5 à 25 % ; 19 par défaut ; le dessin à côté montre la taille)\r\n"
            L"  ・Par défaut : gauche/droite tournent les pages (gauche = suivante), les coins supérieurs gauche/droit mènent à la dernière/première page, les centres haut/bas passent à l'archive ou au dossier précédent/suivant, les zones intérieures du haut lancent « {kb.image_only} » et remontent au dossier parent, et la rangée du bas ouvre la bibliothèque, l'historique, la liste des miniatures et les étoiles\r\n"
            L"  ・Activer « {settings.reversepage} » inverse la gauche et la droite pour les pages et pour la première/dernière page\r\n"
            L"  ・Vous pouvez changer l'action de chaque zone hors du centre dans l'onglet « {settings.tab.click} » des paramètres (le double-clic au centre bascule en plein écran)\r\n"
            L"  ・Les touches indiquées sont celles par défaut. Modifiez-les dans « {settings.tab.shortcuts} » des paramètres\r\n"
            L"\r\n"
            L"■ Ouvrir des archives\r\n"
            L"  ・Prend en charge les archives ZIP, 7z, RAR, TAR (y compris tar.gz et similaires), CBZ, CBR, CB7, CBT et LZH\r\n"
            L"  ・Les PDF et les EPUB d'images s'ouvrent comme un livre, comme les archives\r\n"
            L"  ・Quand une archive est ouverte, ↑ ↓ passe à l'archive précédente ou suivante du même dossier\r\n"
            L"  ・En plein écran dans un dossier, ↑ ↓ passe au dossier précédent ou suivant\r\n"
            L"\r\n"
            L"■ Lire des vidéos et de l'audio\r\n"
            L"  ・Appuyez sur Espace pour basculer lecture/pause\r\n"
            L"  ・Appuyez sur le bouton « A » de la barre de lecture pour activer/désactiver la lecture automatique\r\n"
            L"  ・Le bouton de répétition de la barre de lecture passe de « non » à « ce fichier », puis à l’enchaînement avec la vidéo ou l’audio suivant du même dossier ou de la même archive. Si « {settings.wrap} » est activé, la lecture revient au premier après le dernier\r\n"
            L"\r\n"
            L"■ Miniatures de l'archive\r\n"
            L"  ・À l'ouverture d'une archive, ses images s'affichent d'abord en miniatures à droite. Cliquez sur l'une d'elles pour afficher la page\r\n"
            L"  ・Pendant la lecture d'une page, appuyez sur « {kb.nav_up} » (Alt+↑) pour revenir aux miniatures\r\n"
            L"  ・Tournez la molette en l'enfonçant, ou utilisez Ctrl+molette, pour changer la taille des miniatures\r\n"
            L"  ・Un bouton de la barre d'outils de la visionneuse active « {settings.archivelist} »\r\n"
            L"\r\n"
            L"■ Gestes de la souris\r\n"
            L"  ・Sur la visionneuse et la liste de miniatures à droite, maintenez le bouton droit, déplacez la souris puis relâchez\r\n"
            L"  ・← {kb.nav_back}　→ {kb.nav_forward}　↑ {kb.prev_archive}　↓ {kb.next_archive}　↑↓ {kb.nav_up}　↓← {kb.last_page}　↓→ {kb.first_page}\r\n"
            L"  ・Appuyez sur Échap ou faites un clic gauche pendant le tracé pour annuler\r\n"
            L"  ・Dans l'onglet « {settings.tab.gesture} » des paramètres, vous pouvez modifier les gestes ou tracer aussi avec le bouton gauche\r\n"},
        {L"help.text.view",
            L"■ Affichage double page\r\n"
            L"  ・En mode automatique, les images portrait s'affichent en double page, les paysages seules\r\n"
            L"  ・Appuyez sur 1 pour Simple, 2 pour Double, 3 pour Automatique\r\n"
            L"  ・{kb.binding} (B) : {kb.bind_ltr} / {kb.bind_rtl}\r\n"
            L"\r\n"
            L"■ Zoom (Agrandir / Réduire)\r\n"
            L"  ・Maintenez Ctrl et utilisez la molette pour un zoom fluide\r\n"
            L"  ・Vous pouvez aussi zoomer de façon fluide en tournant la molette tout en l’enfonçant\r\n"
            L"  ・Ctrl+0 remet le zoom à 100 %. Pour la taille réelle, utilisez « {kb.original} »\r\n"
            L"  ・Le bouton cadenas à côté du zoom active ou désactive « {settings.keepzoom} » (clic droit sur le zoom : même effet)\r\n"
            L"\r\n"
            L"■ Rotation\r\n"
            L"  ・Faites pivoter les images avec le bouton de la barre d'outils ou Ctrl+R\r\n"
            L"  ・La rotation est conservée d’une page à l’autre dans le même livre ou dossier (désactivable avec « {settings.keeprotation} » dans les paramètres). Rotation impossible en affichage double page\r\n"
            L"\r\n"
            L"■ Plein écran\r\n"
            L"  ・Appuyez sur F11 pour basculer en plein écran\r\n"
            L"  ・Appuyez sur Échap pour revenir à la vue normale\r\n"
            L"  ・{menu.simple_mode} (X) : masque les barres et garde la barre latérale\r\n"
            L"  ・Le bouton à droite de la barre de navigation, en forme de fenêtre avec un volet inférieur, masque seulement la liste de fichiers et étend l'arborescence jusqu'en bas. Appuyez de nouveau pour la rétablir. Vous pouvez toujours tourner les pages\r\n"
            L"  ・Le bouton voisin, en forme de fenêtre avec un volet supérieur, masque seulement la barre de la visionneuse. Appuyez de nouveau pour la rétablir\r\n"
            L"  ・Le double-clic bascule aussi en plein écran (dans les zones ayant une action, il exécute cette action ; par défaut, seul le centre bascule en plein écran)\r\n"
            L"\r\n"
            L"■ Barres\r\n"
            L"  ・Dans « {settings.display} » des paramètres, vous pouvez masquer la barre d'adresse et la barre d'état\r\n"
            L"  ・La barre d’adresse (où l’on peut saisir un chemin pour y aller) est masquée au départ. Activez « {settings.showaddress} » pour l’afficher\r\n"
            L"  ・Activez-y « {settings.autohidetoolbar} » pour n'afficher la barre que lorsque le curseur est tout en haut du volet droit ; l'image occupe alors tout le volet\r\n"
            L"\r\n"
            L"■ Jauge de pages\r\n"
            L"  ・Approchez le curseur du bas de la visionneuse pour afficher une jauge. Cliquez ou faites glisser pour aller à une page ; une miniature et le numéro de page s'affichent\r\n"
            L"  ・Désactivez-la avec « {settings.pagegauge} » dans l'onglet « {settings.display} » des paramètres\r\n"
            L"  ・Activez « {settings.pagegaugealways} » pour garder sous l'image une fine jauge avec le numéro de page. L'image est ajustée au-dessus, sans chevauchement. Elle n'apparaît pas pour les vidéos ni quand il n'y a qu'une image\r\n"
            L"\r\n"
            L"■ Masquer le curseur\r\n"
            L"  ・Si la souris reste immobile 3 secondes sur l'image, le curseur et l'indication de la zone de clic disparaissent. Ils reviennent dès que vous la bougez. Les clics et la molette fonctionnent toujours pendant ce temps\r\n"
            L"  ・Désactivez-la avec « {settings.hidecursor} » dans l'onglet « {settings.display} » des paramètres\r\n"
            L"\r\n"
            L"■ Tactile\r\n"
            L"  ・Pincez pour zoomer, balayez latéralement pour la page précédente/suivante et faites glisser pour déplacer une image agrandie\r\n"
            L"\r\n"
            L"■ Tourner les pages automatiquement\r\n"
            L"  ・Démarrez-le ou arrêtez-le avec le bouton de lecture de la barre de la visionneuse ou la touche A. Clic droit sur le bouton pour choisir l'intervalle (de 1 à 60 secondes)\r\n"
            L"  ・Activez « Aléatoire » dans le menu pour afficher à chaque fois une page au hasard du dossier ou de l'archive en cours (elle peut se répéter et ne s'arrête pas). En tournant les pages à la main, l'ordre normal est conservé\r\n"
            L"  ・Si vous tournez une page vous-même, il continue et l'attente recommence. À la fin d'un livre, il suit « {settings.wrap} » (s'arrête si désactivé)\r\n"
            L"  ・Il attend sur les pages vidéo et audio et pendant l'affichage d'une liste de miniatures\r\n"
            L"\r\n"
            L"■ {corr.title}\r\n"
            L"  ・Appuyez sur E, ou sur « {settings.correction.open} » à « {corr.title} », dans l’onglet « {settings.display} » des paramètres, pour ouvrir la fenêtre. Vous pouvez tourner les pages pendant qu’elle est ouverte et les changements sont immédiats. Les fichiers d’origine ne sont pas modifiés\r\n"
            L"  ・Choisissez le « {corr.preset} » le plus proche, puis ajustez avec les curseurs. Un clic droit sur un curseur lui rend sa valeur initiale. « {corr.save} » conserve vos propres réglages\r\n"
            L"  ・Maj+E active ou désactive la correction. Avec « {corr.own} », les valeurs de ce livre sont retenues à part\r\n"
            L"  ・Le bouton de la barre est masqué au départ (affichez-le en modifiant la barre). Les vidéos et les miniatures ne sont pas concernées\r\n"
            L"\r\n"
            L"■ {settings.aiupscale}\r\n"
            L"  ・L'IA est « waifu2x ». Entraînée sur de nombreuses illustrations, elle redessine l'image en doublant largeur et hauteur, rend nets les traits et textes flous et supprime le bruit JPEG. Elle est conçue pour les mangas et illustrations ; les photos peuvent perdre leur texture fine\r\n"
            L"  ・Seules les images affichées plus grandes que l'original sont concernées. Pour les petites images, activez « {settings.enlarge} » ou zoomez. Les images plus grandes que l'écran sont affichées réduites et ne changent donc pas\r\n"
            L"  ・L'image normale s'affiche d'abord, puis est remplacée quand le résultat est prêt. Le calcul se fait sur le GPU de ce PC, rien n'est envoyé sur Internet. Un GPU compatible Vulkan est nécessaire. Les fichiers d'origine ne changent pas\r\n"
            L"  ・Sans effet sur les PDF, les vidéos, les images animées, les images avec transparence et celles de plus d'environ 4,2 mégapixels. Attribuez une touche dans « {settings.tab.shortcuts} » des paramètres pour comparer\r\n"
            L"\r\n"
            L"■ Détacher / rattacher la visionneuse\r\n"
            L"  ・Le bouton à droite de la barre de la visionneuse la détache dans sa propre fenêtre. Fermez cette fenêtre pour la remettre en place. Dans cette fenêtre, la barre n’apparaît qu’en amenant le curseur en haut. Activez « {settings.detachedtoolbar} » dans l'onglet « {settings.display} » des paramètres pour la garder visible (sauf pour les vidéos et en plein écran)\r\n"},
        {L"help.text.tree",
            L"■ Quatre modes\r\n"
            L"  ・Mode normal : Affiche les favoris, les dossiers fréquents et les lecteurs\r\n"
            L"  ・Mode bibliothèque : Affiche uniquement les archives et dossiers que vous avez enregistrés\r\n"
            L"    Vous pouvez créer des étagères pour les organiser\r\n"
            L"  ・Mode historique : Liste les archives, vidéos et audios ouverts, les plus récents en premier\r\n"
            L"  ・Mode ★ : affiche les éléments notés, classés par étoiles\r\n"
            L"  ・En mode simple, les petits boutons au-dessus de l’arborescence changent de mode, ouvrent les paramètres et peuvent afficher la barre de la visionneuse\r\n"
            L"  ・En mode simple avec la barre latérale masquée, la rangée de petits boutons peut aussi être masquée (paramètres). Elle apparaît en amenant le curseur en haut de la fenêtre\r\n"
            L"  ・⤒ {ui.treetop}　○ {ui.treereveal}　⤓ {ui.treebottom}\r\n"
            L"\r\n"
            L"■ Favoris\r\n"
            L"  ・Clic droit sur un dossier ou une archive, puis « {ctx.addfav} »\r\n"
            L"  ・Pour en retirer un : clic droit, « {ctx.removefav} » (le fichier n'est pas supprimé)\r\n"
            L"\r\n"
            L"■ Bibliothèque\r\n"
            L"  ・Clic droit, « {ctx.addshelf} » pour ajouter à une étagère\r\n"
            L"  ・Clic droit sur un dossier, « {ctx.shelfascat} » pour ajouter\r\n"
            L"    ses dossiers, archives et images en une fois\r\n"
            L"  ・Une étagère créée ainsi suit le dossier : si son contenu change, elle est mise à jour la prochaine fois qu'elle s'affiche\r\n"
            L"\r\n"
            L"■ Notes par étoiles (1 à 5)\r\n"
            L"  ・Survolez les cinq étoiles de la barre du visualiseur et cliquez pour noter le livre ou l’image affichés. Cliquez de nouveau sur la même note pour l’effacer (aussi avec Ctrl+1 à 5 ou clic droit, « {ctx.rate} »)\r\n"
            L"  ・Le bouton ★ de la barre de navigation affiche l’écran ★ : comme la bibliothèque, avec une étagère par nombre d’étoiles. Cliquez sur un élément pour l’ouvrir à son emplacement. Pour une archive ou un PDF, c’est toute l’archive qui est notée\r\n"
            L"  ・Désactivez-les avec « {settings.starrating} » dans l’onglet « {settings.display} » des paramètres. Vos notes sont conservées\r\n"
            L"\r\n"
            L"■ NAS et autres PC (réseau)\r\n"
            L"  ・Ouvrez « {tree.network} », sous les lecteurs de l’arborescence, pour afficher les NAS et les PC de votre réseau (il faut parfois environ 30 secondes pour tous les trouver)\r\n"
            L"  ・Si le vôtre n’apparaît pas, cliquez sur « {net.add} » et saisissez son nom ou son adresse IP. Pour le retirer, clic droit puis « {net.remove} »\r\n"
            L"  ・Si un mot de passe est nécessaire, Windows le demande. Il n’est pas enregistré dans les paramètres de karikari\r\n"
            L"  ・Si « {net.offline} » s’affiche, repliez l’élément puis dépliez-le pour réessayer\r\n"
            L"\r\n"
            L"■ Filtrer l'arborescence\r\n"
            L"  ・Tapez dans la case de la ligne d'en-tête pour ne garder que les éléments dont le nom contient le texte\r\n"
            L"  ・Mode normal : Cherche dans les dossiers ouverts (pas dans les dossiers fermés)\r\n"
            L"  ・Mode bibliothèque : Cherche dans toutes vos étagères et leurs livres\r\n"
            L"  ・Les correspondances sont en gras. Videz la case pour revenir\r\n"
            L"  ・Changer de mode vide la case\r\n"},
        {L"help.text.file",
            L"■ Liste de fichiers\r\n"
            L"  ・Utilisez les boutons en haut pour basculer entre vue liste et grille (miniatures)\r\n"
            L"  ・Dans la grille, utilisez Ctrl+molette, ou tournez la molette en la maintenant enfoncée, pour changer la taille des miniatures\r\n"
            L"  ・{nav.hover} (P) : s'affiche au survol d'une image ou d'une archive\r\n"
            L"\r\n"
            L"■ Renommer\r\n"
            L"  ・Sélectionnez un fichier ou dossier et appuyez sur F2 pour modifier le nom\r\n"
            L"\r\n"
            L"■ Supprimer des fichiers\r\n"
            L"  ・Appuyez sur Suppr ou utilisez le menu contextuel pour supprimer\r\n"
            L"  ・Les fichiers supprimés vont dans la Corbeille. Là où elle n'est pas disponible (réseau, etc.),\r\n"
            L"    une confirmation est demandée avant la suppression définitive\r\n"
            L"\r\n"
            L"■ Filtrer les fichiers\r\n"
            L"  ・Saisissez du texte dans le champ au-dessus de la liste de fichiers\r\n"
            L"    pour n'afficher que les fichiers correspondants\r\n"
            L"\r\n"
            L"■ Rechercher dans les sous-dossiers (filtre profond)\r\n"
            L"  ・Le bouton loupe à droite du champ de filtre de l’arbre (Ctrl+Maj+F) fait chercher le champ en profondeur. Appuyez à nouveau pour revenir\r\n"
            L"  ・Saisissez une partie du nom et appuyez sur Entrée pour parcourir tous les dossiers sous le dossier sélectionné dans l’arbre (sans regarder dans les archives)\r\n"
            L"  ・L’arbre n’affiche alors que le chemin jusqu’à ce dossier et les dossiers, archives, images et vidéos dont le nom correspond, en gras\r\n"
            L"  ・Cliquez sur une ligne pour l’ouvrir comme dans l’arbre normal (une image ouvre son dossier et s’affiche)\r\n"
            L"  ・Faites un clic droit sur un dossier et choisissez « Rechercher dans ce dossier… » pour chercher à partir de là\r\n"
            L"  ・Les mots séparés par des espaces doivent tous figurer dans le nom. Échap arrête ; vider le champ rétablit l’arbre\r\n"},
        {L"help.text.settings",
            L"  ・La langue et le thème ({settings.theme.light} / {settings.theme.dark}) changent dès la sélection\r\n"
            L"    et sont enregistrés avec « {settings.ok} »\r\n"
            L"  ・Les autres paramètres s'appliquent avec « {settings.ok} »\r\n"
            L"\r\n"
            L"■ Modifier les raccourcis clavier\r\n"
            L"  ・Personnalisez toutes les touches dans l'onglet « {settings.tab.shortcuts} » des paramètres\r\n"
            L"  ・Vous pouvez attribuer plusieurs touches à une même action\r\n"
            L"  ・Boutons de souris, molette, F13-F24 et touches multimédias sont aussi attribuables\r\n"
            L"\r\n"
            L"■ Modifier les gestes de la souris\r\n"
            L"  ・Ajoutez, modifiez et supprimez des gestes dans l'onglet « {settings.tab.gesture} ». Tracez-les ou utilisez les boutons fléchés\r\n"
            L"  ・Vous pouvez aussi choisir le bouton (droit ou gauche), l'affichage du tracé et sa couleur\r\n"
            L"  ・Le menu contextuel du volet droit (visionneuse et liste) est désactivé par défaut. Vous pouvez l'activer dans cet onglet\r\n"
            L"\r\n"
            L"■ Choisir et réorganiser les boutons des barres\r\n"
            L"  ・Cliquez sur « {toolbar.edit} » à « {settings.toolbarbuttons} », dans l’onglet « {settings.display} ». Les paramètres sont enregistrés et fermés, et la modification commence\r\n"
            L"  ・Faites glisser les boutons pour les déplacer. Clic droit sur une barre pour les afficher ou les masquer (« {toolbar.reset} » s’y trouve aussi)\r\n"
            L"  ・Quand vous avez fini, cliquez sur « {toolbar.done} » ou appuyez sur Échap\r\n"},
    };
}

static void LoadDe()
{
    g_strings = {
        {L"tree.desktop",    L"Desktop"},
        {L"tree.downloads",  L"Downloads"},
        {L"tree.documents",  L"Dokumente"},
        {L"tree.pictures",   L"Bilder"},
        {L"tree.videos",     L"Videos"},
        {L"tree.music",      L"Musik"},
        {L"tree.localdisk",  L"Lokaler Datenträger"},
        {L"tree.network", L"Netzwerk"},
        {L"net.searching", L"Suche läuft…"},
        {L"net.none", L"Nichts gefunden"},
        {L"net.add", L"NAS oder Freigabe hinzufügen…"},
        {L"net.rescan", L"Erneut suchen"},
        {L"net.remove", L"Aus der Liste entfernen"},
        {L"net.addtitle", L"NAS oder Freigabe hinzufügen"},
        {L"net.prompt", L"Name oder IP des NAS (z. B. 192.168.1.10)"},
        {L"net.badname", L"Dieser Name kann nicht verwendet werden"},
        {L"net.offline", L"Keine Verbindung möglich"},
        {L"net.denied", L"Zugriff verweigert"},
        {L"list.name",       L"Name"},
        {L"list.size",       L"Größe"},
        {L"list.type",       L"Typ"},
        {L"list.date",       L"Änderungsdatum"},
        {L"list.filter",     L"Filter"},
        {L"type.folder",     L"Ordner"},
        {L"type.file",       L"Datei"},
        {L"type.jpeg",       L"JPEG-Bild"},
        {L"type.png",        L"PNG-Bild"},
        {L"type.svg",        L"SVG-Bild"},
        {L"type.psd",        L"PSD-Bild"},
        {L"type.gif",        L"GIF-Bild"},
        {L"type.bmp",        L"BMP-Bild"},
        {L"type.webp",       L"WebP-Bild"},
        {L"type.avif",       L"AVIF-Bild"},
        {L"type.tiff",       L"TIFF-Bild"},
        {L"type.ico",        L"Symbol"},
        {L"type.zip",        L"ZIP-Archiv"},
        {L"type.7z",         L"7z-Archiv"},
        {L"type.rar",        L"RAR-Archiv"},
        {L"type.lzh",        L"LZH-Archiv"},
        {L"type.pdf",        L"PDF-Dokument"},
        {L"type.epub",       L"EPUB-E-Book"},
        {L"ctx.fullscreen",      L"Vollbild"},
        {L"ctx.copyimage",       L"Bild kopieren"},
        {L"ctx.copypath",        L"Pfad kopieren"},
        {L"ctx.copyparentpath",  L"Übergeordneten Pfad kopieren"},
        {L"ctx.openassoc",       L"Mit Standard-App öffnen"},
        {L"ctx.explorer",        L"Im Explorer anzeigen"},
        {L"ctx.addfav",          L"Zu Favoriten hinzufügen"},
        {L"ctx.removefav",       L"Aus Favoriten entfernen"},
        {L"ctx.removehistory",   L"Aus dem Verlauf entfernen"},
        {L"ui.stars",          L"Markiert"},
        {L"settings.toolbarbuttons", L"Schaltflächen oben im Fenster ändern"},
        {L"toolbar.edit", L"Ändern..."},
        {L"corr.title", L"Bildkorrektur"},
        {L"corr.on", L"Korrektur anwenden"},
        {L"corr.own", L"Eigene Einstellungen für dieses Buch"},
        {L"corr.preset", L"Vorgabe"},
        {L"corr.preset.custom", L"(Manuell)"},
        {L"corr.preset.none", L"Keine Korrektur"},
        {L"corr.preset.line", L"Blasse Linien verstärken"},
        {L"corr.preset.yellow", L"Vergilbtes Buch"},
        {L"corr.preset.dark", L"Dunkler Scan"},
        {L"corr.preset.night", L"Lesen bei Nacht"},
        {L"corr.save", L"Speichern..."},
        {L"corr.savename", L"Name der Vorgabe"},
        {L"corr.delete", L"Löschen"},
        {L"corr.tab.basic", L"Basis"},
        {L"corr.tab.color", L"Farbe"},
        {L"corr.tab.tone", L"Tonwerte"},
        {L"corr.tab.edge", L"Kanten"},
        {L"corr.auto", L"Automatisch"},
        {L"corr.brightness", L"Helligkeit"},
        {L"corr.contrast", L"Kontrast"},
        {L"corr.sharpen", L"Schärfe"},
        {L"corr.gray", L"Schwarzweiß"},
        {L"corr.tone", L"Farbe"},
        {L"corr.tone.color", L"Original"},
        {L"corr.tone.gray", L"Schwarzweiß"},
        {L"corr.tone.sepia", L"Sepia"},
        {L"corr.paper", L"Vergilbung entfernen"},
        {L"corr.temperature", L"Farbtemperatur"},
        {L"corr.saturation", L"Sättigung"},
        {L"corr.invert", L"Hell und Dunkel umkehren"},
        {L"corr.gamma", L"Gamma"},
        {L"corr.inblack", L"Eingang Schwarz"},
        {L"corr.inwhite", L"Eingang Weiß"},
        {L"corr.outblack", L"Ausgang Schwarz"},
        {L"corr.outwhite", L"Ausgang Weiß"},
        {L"corr.curve", L"Gradationskurve"},
        {L"corr.ch.all", L"Alle"},
        {L"corr.ch.red", L"Rot"},
        {L"corr.ch.green", L"Grün"},
        {L"corr.ch.blue", L"Blau"},
        {L"corr.curvereset", L"Kurve zurücksetzen"},
        {L"corr.curvenote", L"Klicken Sie auf die Linie, um einen Punkt hinzuzufügen, und ziehen Sie ihn an die gewünschte Stelle. Ein Rechtsklick auf einen Punkt entfernt ihn. Die graue Fläche zeigt die Helligkeitsverteilung der aktuellen Seite"},
        {L"corr.radius", L"Radius"},
        {L"corr.threshold", L"Schwelle"},
        {L"corr.blur", L"Weichzeichnen"},
        {L"corr.compare", L"Halten: Original zeigen"},
        {L"corr.reset", L"Zurücksetzen"},
        {L"corr.close", L"Schließen"},
        {L"settings.correction.open", L"Öffnen..."},
        {L"kb.correction", L"Fenster für Bildkorrektur"},
        {L"kb.correction_toggle", L"Bildkorrektur ein/aus"},
        {L"settings.toolbarbuttons.note", L"Blenden Sie nicht benötigte Schaltflächen aus oder ändern Sie die Reihenfolge. Dieses Fenster wird geschlossen (Änderungen werden gespeichert), und eine Anleitung erscheint"},
        {L"settings.correction.note", L"Macht blasse Linien, vergilbte Seiten und dunkle Scans besser lesbar. Die Originaldateien bleiben unverändert"},
        {L"toolbar.help.title", L"Schaltflächen werden bearbeitet"},
        {L"toolbar.help", L"• Verschieben: Schaltfläche mit der linken Maustaste ziehen (auf beide Seiten möglich)\n• Aus- / einblenden: Rechtsklick auf die Leiste und Häkchen ändern\n• Zurücksetzen: „Standardschaltflächen wiederherstellen“ im Rechtsklickmenü\n\nWenn Sie fertig sind, drücken Sie die Schaltfläche unten oder Esc"},
        {L"toolbar.done", L"Bearbeitung beenden"},
        {L"toolbar.zoomnumber", L"Zoomstufe in Prozent"},
        {L"toolbar.pagenumber", L"Seitenzahl"},
        {L"toolbar.reset", L"Standardschaltflächen wiederherstellen"},
        {L"toolbar.arrangetip", L"Ziehen zum Anordnen, Rechtsklick zum Ein-/Ausblenden (Esc zum Beenden)"},
        {L"viewer.detach",     L"Betrachter in ein eigenes Fenster lösen"},
        {L"viewer.attach",     L"Betrachter ins Hauptfenster zurückholen"},
        {L"ctx.removestar",    L"Stern entfernen"},
        {L"stars.unrated", L"Ohne Bewertung"},
        {L"ctx.rate", L"Bewerten"},
        {L"ctx.rateclear", L"Bewertung entfernen"},
        {L"status.ratingRemoved", L"Bewertung entfernt"},
        {L"stars.empty",       L"Noch nichts vorhanden (mit den Sternen über dem Viewer bewerten)"},
        {L"history.empty",     L"Noch kein Verlauf"},
        {L"dlg.starsclear",    L"Alle Sterne entfernen?"},
        {L"ctx.removemissingstars", L"Nicht gefundene Sterne entfernen (%d)"},
        {L"dlg.removemissingstars", L"%d Sterne entfernen, deren Dateien nicht gefunden werden?"},
        {L"shelf.empty",         L"Dieses Regal enthält noch keine Bücher"},
        {L"shelf.books",         L"%d Bücher"},
        {L"folder.empty",        L"Dieser Ordner ist leer"},
        {L"shelf.none",          L"Noch keine Regale"},
        {L"ctx.rename",          L"Umbenennen"},
        {L"ctx.delete",          L"Löschen"},
        {L"ctx.properties",      L"Eigenschaften"},
        {L"open.media", L"Bilder, Archive, Video und Audio"},
        {L"open.all", L"Alle Dateien"},
        {L"dlg.confirm",    L"Bestätigen"},
        {L"dlg.delete",     L"\"%s\" löschen?"},
        {L"dlg.settings",   L"Einstellungen"},
        {L"status.cantplay",     L"Wiedergabe nicht möglich (libmpv-2.dll platzieren)"},
        {L"status.cantopen",     L"Archiv kann nicht geöffnet werden (7z.dll nicht gefunden)"},
        {L"notice.extract",      L"Bitte entpacken Sie die gesamte ZIP-Datei, bevor Sie karikari starten.\n\nBeim Start direkt aus der ZIP-Datei können benötigte Dateien nicht geladen werden. Archive und Videos lassen sich nicht öffnen, und Einstellungen bleiben nicht erhalten."},
        {L"notice.missing",      L"Eine benötigte Datei konnte nicht geladen werden. Archive lassen sich nicht öffnen.\nBitte legen Sie sie in denselben Ordner wie karikari.exe."},
        {L"status.loading",      L"Laden..."},
        {L"status.loadfailed", L"Bild kann nicht geladen werden (beschädigt oder nicht unterstützt)"},
        {L"status.encrypted", L"Passwortgeschützte Archive werden nicht unterstützt"},
        {L"status.nofiles", L"Keine anzeigbaren Dateien"},
        {L"status.notfound", L"Datei nicht gefunden"},
        {L"viewer.zone.prevpage", L"Vorherige Seite"},
        {L"viewer.zone.nextpage", L"Nächste Seite"},
        {L"viewer.zone.prevbook", L"Vorheriges Archiv"},
        {L"viewer.zone.nextbook", L"Nächstes Archiv"},
        {L"viewer.zone.prevfolder", L"Vorheriger Ordner"},
        {L"viewer.zone.nextfolder", L"Nächster Ordner"},
        {L"status.nospace", L"Nicht genug Speicherplatz, um das innere Archiv zu öffnen"},
        {L"nav.history",    L"Verlauf"},
        {L"nav.favorites",  L"Favoriten"},
        {L"ui.folder",      L"Ordner"},
        {L"ui.treetop",     L"Nach ganz oben"},
        {L"ui.treebottom",  L"Nach ganz unten"},
        {L"ui.treereveal",  L"Aktuellen Ort anzeigen"},
        {L"ui.address",     L" Adresse(A)"},
        {L"ui.bookshelf",   L"Bücherregal"},
        {L"ui.history",     L"Verlauf"},
        {L"ui.settings",    L"Einstellungen"},
        {L"ui.help",        L"Hilfe"},
        {L"nav.back",       L"Zurück"},
        {L"nav.forward",    L"Vorwärts"},
        {L"nav.up",         L"Nach oben"},
        {L"nav.simple_viewertb", L"Viewer-Symbolleiste anzeigen (einfacher Modus)"},
        {L"nav.refresh",    L"Aktualisieren"},
        {L"nav.list",       L"Listenansicht"},
        {L"nav.grid",       L"Rasteransicht"},
        {L"nav.hover",      L"Hover-Vorschau"},
        {L"nav.toggle_bars", L"Leisten ausblenden"},
        {L"nav.toggle_sidebar", L"Seitenleiste ausblenden"},
        {L"nav.toggle_viewertb", L"Betrachter-Leiste ausblenden"},
        {L"nav.toggle_navbar", L"Navigationsleiste ausblenden"},
        {L"nav.toggle_addressbar", L"Adressleiste ein/aus"},
        {L"menu.open",        L"Öffnen..."},
        {L"menu.open_folder", L"Ordner öffnen..."},
        {L"menu.simple_mode", L"Einfacher Modus"},
        {L"kb.fit_window",  L"An Fenster anpassen"},
        {L"kb.fit_width",   L"An Breite anpassen"},
        {L"kb.fit_height",  L"An Höhe anpassen"},
        {L"kb.original",    L"Originalgröße"},
        {L"kb.zoom_in",     L"Vergrößern"},
        {L"kb.zoom_out",    L"Verkleinern"},
        {L"kb.view_auto",   L"Automatisch"},
        {L"kb.view_single", L"Einzelseite"},
        {L"kb.view_spread", L"Doppelseite"},
        {L"kb.binding",     L"Bindungsrichtung"},
        {L"kb.rotate",      L"Im UZS drehen"},
        {L"kb.prev_page",      L"Vorherige Seite"},
        {L"kb.next_page",      L"Nächste Seite"},
        {L"kb.first_page",     L"Erste Seite"},
        {L"kb.last_page",      L"Letzte Seite"},
        {L"kb.prev_archive",   L"Vorheriges Archiv"},
        {L"kb.next_archive",   L"Nächstes Archiv"},
        {L"kb.nav_back",       L"Zurück"},
        {L"kb.nav_forward",    L"Vorwärts"},
        {L"kb.nav_up",         L"Übergeordneter Ordner"},
        {L"kb.open_item",      L"Öffnen/Erweitern"},
        {L"kb.fullscreen",     L"Vollbild"},
        {L"kb.zoom_reset",     L"Zoom zurücksetzen"},
        {L"kb.copy_image",     L"Bild kopieren"},
        {L"kb.rotate_ccw",     L"Gegen den UZS drehen"},
        {L"kb.rename",         L"Umbenennen"},
        {L"kb.delete_file",    L"Datei löschen"},
        {L"kb.play_pause",     L"Wiedergabe/Pause"},
        {L"kb.refresh",        L"Aktualisieren"},
        {L"kb.help",           L"Hilfe"},
        {L"kb.escape",         L"Vollbild beenden"},
        {L"kb.bookshelf",      L"Bücherregal umschalten"},
        {L"kb.history",        L"Verlauf umschalten"},
        {L"kb.stars",         L"Markierte umschalten"},
        {L"kb.keep_zoom",     L"Zoom beibehalten"},
        {L"kb.simple_viewer_toolbar", L"Viewer-Symbolleiste anzeigen (einfacher Modus)"},
        {L"kb.list_view",      L"Listenansicht"},
        {L"kb.grid_view",      L"Rasteransicht"},
        {L"kb.hover_preview",  L"Hover-Vorschau"},
        {L"kb.settings",       L"Einstellungen"},
        {L"kb.view_cycle",     L"Ansichtsmodus wechseln"},
        {L"kb.image_only",    L"Nur Bild (einfacher Modus + Seitenleiste ausblenden)"},
        {L"kb.page_list",     L"Miniaturansicht"},
        {L"kb.search",     L"Tiefer Filter"},
        {L"ui.search",     L"Tiefer Filter (in Unterordnern suchen)"},
        {L"search.cue",     L"Unter „%s“ suchen…"},
        {L"search.running",     L"Suche…"},
        {L"search.count",     L"%d gefunden"},
        {L"search.limit",     L"%d gefunden (Grenze)"},
        {L"ctx.searchhere",     L"In diesem Ordner suchen…"},
        {L"kb.slideshow",     L"Automatisch blättern"},
        {L"kb.detach_viewer",  L"Betrachter lösen / zurückholen"},
        {L"kb.rate_1", L"Mit 1 Stern bewerten"},
        {L"kb.rate_2", L"Mit 2 Sternen bewerten"},
        {L"kb.rate_3", L"Mit 3 Sternen bewerten"},
        {L"kb.rate_4", L"Mit 4 Sternen bewerten"},
        {L"kb.rate_5", L"Mit 5 Sternen bewerten"},
        {L"kb.slideshow_shuffle",     L"Zufälliges automatisches Umblättern"},
        {L"slideshow.shuffle",     L"Zufällig"},
        {L"slideshow.interval",     L"Intervall für automatisches Blättern"},
        {L"slideshow.seconds",     L"%d Sekunden"},
        {L"slideshow.second1",     L"%d Sekunde"},
        {L"slideshow.tip",     L"Rechtsklick zum Wählen des Intervalls"},
        {L"kb.bind_ltr",       L"Linksbindung"},
        {L"kb.bind_rtl",       L"Rechtsbindung"},
        {L"ctx.addshelf",       L"Zum Bücherregal hinzufügen"},
        {L"ctx.removeshelf",    L"Aus Bücherregal entfernen"},
        {L"ctx.newshelf",       L"Neues Regal erstellen..."},
        {L"ctx.shelfascat",     L"Ordner als Regal hinzufügen"},
        {L"ctx.shelfname",      L"Neues Regal erstellen"},
        {L"ctx.shelfprompt",    L"Regalname eingeben:"},
        {L"ctx.deleteshelf",    L"Dieses Regal löschen"},
        {L"sort.asc",           L"Aufsteigend"},
        {L"sort.desc",          L"Absteigend"},
        {L"ui.clearall",        L"Alle löschen"},
        {L"ui.renamethis",      L"Umbenennen"},
        {L"ui.filter",          L"Filter..."},
        {L"edit.undo", L"Rückgängig"},
        {L"edit.cut", L"Ausschneiden"},
        {L"edit.copy", L"Kopieren"},
        {L"edit.paste", L"Einfügen"},
        {L"edit.delete", L"Löschen"},
        {L"edit.selectall", L"Alles auswählen"},
        {L"drive.network",      L"Netzlaufwerk"},
        {L"drive.removable",    L"Wechseldatenträger"},
        {L"drive.cdrom",        L"CD/DVD-Laufwerk"},
        {L"drive.local",        L"Lokaler Datenträger"},
        {L"media.repeat.off",   L"Wiederholung: aus"},
        {L"media.repeat.one",   L"Wiederholung: diese Datei"},
        {L"media.repeat.next",  L"Wiederholung: mit nächstem Video oder Audio fortfahren"},
        {L"media.autoplay",     L"Automatische Wiedergabe"},
        {L"media.speed",        L"Wiedergabegeschwindigkeit"},
        {L"media.volume",       L"Lautstärke"},
        {L"dlg.bookshelfclear", L"Alle Einträge im Bücherregal löschen?"},
        {L"dlg.shelfdelete", L"Dieses Regal löschen? (Die Dateien selbst werden nicht gelöscht.)"},
        {L"dlg.historyclear",   L"Gesamten Verlauf löschen?"},
        {L"group.today",        L"Heute"},
        {L"group.yesterday",    L"Gestern"},
        {L"group.thisweek",     L"Diese Woche"},
        {L"group.lastweek",     L"Letzte Woche"},
        {L"group.older",        L"Älter"},
        // Einstellungsdialog
        {L"settings.tab.general",   L"Allgemein"},
        {L"settings.tab.shortcuts", L"Tastenkürzel"},
        {L"settings.nav",           L"Navigation"},
        {L"settings.wrap",          L"An Enden wiederholen"},
        {L"settings.spreadfirst",   L"Erste Seite einzeln anzeigen"},
        {L"settings.spreadfirst.note", L"In der Doppelseitenansicht wird nur die erste Seite (das Cover) allein gezeigt"},
        {L"settings.reversepage",   L"Rechts zur nächsten Seite (Seitentasten und Bildschirmklicks links/rechts)"},
        {L"settings.clickzones",    L"Klicks auf das Bild verwenden"},
        {L"settings.zonemore", L"Mehr Bereiche (20 an den Rändern)"},
        {L"settings.gesture",      L"Mausgesten verwenden"},
        {L"settings.gesturetrail", L"Gestenspur anzeigen"},
        {L"settings.gesturecolor", L"Spurfarbe"},
        {L"settings.gesturecolor.orange", L"Orange"},
        {L"settings.gesturecolor.green", L"Grün"},
        {L"settings.gesturecolor.cyan", L"Cyan"},
        {L"settings.gesturecolor.red", L"Rot"},
        {L"settings.gesturecolor.yellow", L"Gelb"},
        {L"settings.gesturecolor.system", L"Windows-Akzentfarbe"},
        {L"settings.viewermenu", L"Kontextmenü im rechten Bereich anzeigen (Betrachter und Liste)"},
        {L"settings.gesturebutton", L"Gestentaste"},
        {L"settings.gesturebutton.right", L"Rechte Taste"},
        {L"settings.gesturebutton.left", L"Linke Taste (nur Betrachter)"},
        {L"settings.gesturebutton.both", L"Rechts und links (links nur im Betrachter)"},
        {L"settings.tab.gesture", L"Mausgesten"},
        {L"settings.tab.click", L"Bildschirmklicks"},
        {L"settings.zone.none", L"Keine"},
        {L"settings.zone.help", L"Das Bild ist in Bereiche geteilt; wählen Sie für jeden Bereich außer der Mitte die Aktion des Linksklicks. In der Mitte schaltet ein Doppelklick in den Vollbildmodus, Ziehen verschiebt das Bild."},
        {L"settings.zone.edge", L"Größe der Klickbereiche (%). Ein kleinerer Wert macht die Bereiche links/rechts und oben/unten schmaler und die Mitte, die nichts tut, größer"},
        {L"settings.zone.prevbook", L"Vorheriges Archiv / vorheriger Ordner"},
        {L"settings.zone.nextbook", L"Nächstes Archiv / nächster Ordner"},
        {L"settings.gesture.add", L"Hinzufügen"},
        {L"settings.gesture.edit", L"Ändern"},
        {L"settings.gesture.remove", L"Entfernen"},
        {L"settings.gesture.reset", L"Gesten zurücksetzen"},
        {L"settings.gesture.draw", L"Hier mit gedrückter Maustaste zeichnen"},
        {L"settings.gesture.clear", L"Löschen"},
        {L"settings.gesture.title", L"Geste bearbeiten"},
        {L"settings.gesture.limit", L"Höchstens 4 Striche. Dieselbe Richtung nicht zweimal hintereinander"},
        {L"settings.fileload",      L"Datei laden"},
        {L"settings.recursive",     L"Unterordner anzeigen"},
        {L"settings.recursive.note", L"Beim Öffnen eines Ordners werden auch die Bilder seiner Unterordner aufgelistet"},
        {L"settings.media",         L"Medien"},
        {L"settings.autoplay",      L"Automatische Wiedergabe"},
        {L"settings.perf",          L"Leistung"},
        {L"settings.memsection",    L"Arbeitsspeicher"},
        {L"settings.cache",         L"Cache-Limit"},
        {L"settings.cache.note", L"Speichergrenze für vorab geladene Bilder. Je größer, desto schneller erscheinen frühere Seiten beim Zurückblättern"},
        {L"settings.thumbdisksection", L"Gespeicherte Vorschaubilder"},
        {L"settings.thumbdisk",     L"Cover von Archiven und Ordnern speichern (nächstes Mal schneller)"},
        {L"settings.thumbdiskmb",   L"Limit (MB)"},
        {L"settings.thumbdiskused", L"Belegt: %s"},
        {L"settings.thumbdiskclear",L"Gespeicherte Vorschaubilder löschen"},
        {L"settings.thumbdisknote",  L"Über dem Limit werden die am längsten nicht genutzten automatisch gelöscht."},
        {L"settings.thumbdiskclearconfirm", L"Alle gespeicherten Vorschaubilder (%s) löschen?\n\nDie Originalbilder und Archive werden nicht gelöscht.\nVorschaubilder werden beim nächsten Anzeigen neu erstellt (das dauert dann etwas länger)."},
        {L"settings.display",       L"Anzeige"},
        {L"settings.uisection", L"Oberfläche"},
        {L"settings.enlarge",       L"Kleine Bilder bei „An Fenster anpassen“ vergrößern"},
        {L"settings.archivelist",   L"Beim Öffnen eines Archivs Miniaturansichten zeigen"},
        {L"settings.keepzoom",      L"Zoom beim Seitenwechsel beibehalten (nächste Seite ab Leseanfang zeigen)"},
        {L"settings.keeprotation",  L"Bilddrehung im selben Buch oder Ordner beibehalten"},
        {L"settings.theme", L"Design"},
        {L"settings.theme.light", L"Hell"},
        {L"settings.theme.dark", L"Dunkel"},
        {L"settings.checkupdate", L"Beim Start nach Updates suchen"},
        {L"settings.language", L"Sprache"},
        {L"settings.updates", L"Updates"},
        {L"notice.openfail", L"Der Browser konnte nicht geöffnet werden. Bitte diese Seite öffnen:"},
        {L"notice.copyurl", L"URL kopieren"},
        {L"settings.threshold",     L"Hochformat bis (Breite/Höhe)"},
        {L"settings.threshold.note", L"In der Ansicht „Automatisch“ gelten Seiten mit Breite ÷ Höhe bis zu diesem Wert als Hochformat und werden nebeneinander gezeigt"},
        {L"settings.thumbsize",     L"Miniaturbildgröße"},
        {L"settings.thumbsize.note", L"Größe der Bilder in der Rasteransicht (Miniaturliste)"},
        {L"settings.previewsize",   L"Vorschaugröße"},
        {L"settings.previewsize.note", L"Wenn die Vorschau in der Navigationsleiste an ist: Größe der Vorschau, wenn der Mauszeiger auf einem Bild oder Archiv im Baum oder in Listen ruht"},
        {L"settings.fontsize",      L"Schriftgröße"},
        {L"settings.fontsize.note", L"Schriftgröße links und unten: Baum, Dateiliste, Verlauf, Statusleiste usw."},
        {L"settings.navbarscale",      L"Größe der Navigationsleisten-Schaltflächen (%)"},
        {L"settings.navbarscale.note", L"Größe der Schaltflächen in der obersten Zeile (Zurück, Vor, Bücherregal, Einstellungen usw.). 50 bis 100; 100 ist die Originalgröße"},
        {L"settings.showaddress",   L"Adressleiste anzeigen"},
        {L"settings.showstatus",    L"Statusleiste anzeigen"},
        {L"settings.autohidetoolbar", L"Betrachter-Leiste nur beim Darüberfahren anzeigen"},
        {L"settings.detachedtoolbar", L"Leiste im gelösten Fenster immer anzeigen"},
        {L"settings.hidefilelist", L"Nur die Dateiliste ausblenden (Baum vergrößern)"},
        {L"settings.simplehidesidenav", L"Im einfachen Modus bei ausgeblendeter Seitenleiste auch die kleine Schaltflächenzeile ausblenden"},
        {L"settings.simplehidesidenav.note", L"Mit dem Mauszeiger an den oberen Fensterrand fahren, um die Zeile über dem Bild anzuzeigen"},
        {L"settings.pagegauge",       L"Seitenleiste anzeigen, wenn der Cursor unten im Betrachter ist"},
        {L"settings.pagegaugealways", L"Seitenanzeige immer einblenden (ohne das Bild zu verdecken)"},
        {L"settings.hidecursor",      L"Cursor ausblenden, wenn die Maus über dem Bild nicht bewegt wird"},
        {L"settings.aisection", L"KI"},
        {L"settings.aiupscale", L"Vergrößerte Bilder mit KI verbessern"},
        {L"settings.aiupscale.note", L"„waifu2x“, eine Vergrößerungs-KI für Manga und Illustrationen, zeichnet das Bild in doppelter Größe mit klaren Linien und Texten neu und entfernt JPEG-Rauschen. Sie läuft auf der GPU dieses PCs und sendet keine Bilder nach außen. Die Originaldateien bleiben unverändert. Wirkt nur bei Bildern, die größer als im Original angezeigt werden"},
        {L"status.ainotavailable", L"KI-Verbesserung ist auf diesem PC nicht verfügbar"},
        {L"settings.starrating", L"Sternebewertung (1–5) verwenden"},
        {L"settings.starrating.note", L"Wenn aktiviert, bewerten Sie Bücher und Bilder per Klick auf die Sterne in der Leiste mit 1 bis 5. Bewertetes wird in der ★-Ansicht nach Sternen sortiert"},
        {L"settings.action",        L"Aktion"},
        {L"settings.key",           L"Taste"},
        {L"settings.addkey",        L"Eingabe hinzufügen..."},
        {L"settings.removekey",     L"Eingabe entfernen"},
        {L"settings.resetkeys",     L"Tastenkürzel zurücksetzen"},
        {L"settings.resetall",      L"Alles zurücksetzen"},
        {L"settings.ok",            L"OK"},
        {L"settings.cancel",        L"Abbrechen"},
        {L"settings.resetconfirm",  L"Alle Einstellungen zurücksetzen?"},
        {L"settings.keycapture",    L"Tasteneingabe"},
        {L"settings.keyprompt",     L"Taste oder Maustaste drücken oder Mausrad drehen.\n\nDoppelklick und Ctrl / Shift / Alt + Links-/Rechtsklick\nin diesem Fenster ausführen."},
        {L"input.left", L"Linksklick"},
        {L"input.right", L"Rechtsklick"},
        {L"input.middle", L"Mittlere Taste"},
        {L"input.x1", L"Zurück-Maustaste"},
        {L"input.x2", L"Vorwärts-Maustaste"},
        {L"input.wheel_up", L"Mausrad hoch"},
        {L"input.wheel_down", L"Mausrad runter"},
        {L"input.tilt_left", L"Rad nach links"},
        {L"input.tilt_right", L"Rad nach rechts"},
        {L"input.mid_wheel_up", L"Mittlere Taste + Mausrad hoch"},
        {L"input.mid_wheel_down", L"Mittlere Taste + Mausrad runter"},
        {L"input.dblclick", L"Doppelklick"},
        {L"input.gesture", L"Geste"},
        {L"gesture.none", L"(keine)"},
        {L"settings.keyprompt.gesture", L"Mit gedrückter rechter Taste ziehen, um eine Mausgeste zuzuweisen."},
        {L"kb.zoom_in_smooth", L"Sanft vergrößern"},
        {L"kb.zoom_out_smooth", L"Sanft verkleinern"},
        {L"settings.keyconflict", L"Diese Eingabe ist bereits der obigen Aktion zugewiesen. Neu zuweisen?"},
        // Hilfedialog
        {L"help.title",         L"Hilfe - Wie man karikari benutzt"},
        {L"help.tab.basic",     L"Grundlagen"},
        {L"help.tab.view",      L"Anzeigemodus"},
        {L"help.tab.tree",      L"Baumansicht"},
        {L"help.tab.file",      L"Dateioperationen"},
        {L"help.tab.settings",  L"Einstellungen"},
        {L"help.tab.about",     L"Über"},
        {L"help.version",       L"Version 1.0.0"},
        {L"help.subtitle",      L"Bild-, Video- und Archiv-Viewer"},
        {L"help.authorlabel",   L"Autor:"},
        {L"help.authorname",    L"shimao"},
        {L"help.desclabel",     L"Beschreibung:"},
        {L"help.desc1",         L"ZIP/RAR/7z-Archive direkt durchsuchen. Unterstützt Doppelseitenansicht und Videowiedergabe."},
        {L"help.desc2",         L""},
        {L"help.close",         L"Schließen"},
        {L"help.checkupdate",    L"Nach Updates suchen"},
        {L"help.update.checking", L"Überprüfe..."},
        {L"help.update.latest",  L"Sie verwenden die neueste Version"},
        {L"help.update.available", L"v%s verfügbar"},
        {L"update.popup", L"Eine neue Version %s ist verfügbar.\nDownloadseite öffnen?"},
        {L"help.update.error",   L"Konnte nicht überprüfen"},
        {L"help.update.download", L"Herunterladen"},
        {L"help.text.basic",
            L"■ Bilder ansehen\r\n"
            L"  ・Wählen Sie einen Ordner oder ein Archiv aus dem Baum oder der Dateiliste links\r\n"
            L"  ・Verwenden Sie die Tasten ← → oder das Mausrad zum Blättern\r\n"
            L"  ・Drücken Sie Pos1 / Ende, um zur ersten oder letzten Seite zu springen\r\n"
            L"  ・„{settings.clickzones}“ ist von Anfang an eingeschaltet (umschalten mit der Cursor-Schaltfläche in der Betrachter-Leiste). Das Bild ist in 13 Bereiche geteilt, jeder mit eigener Aktion\r\n"
            L"  ・Mit „{settings.zonemore}“ im Reiter „{settings.tab.click}“ werden die obere und untere Reihe in 7 und die linke und rechte Spalte in oben / Mitte / unten geteilt, also 20 Bereiche an den Rändern (die neuen Bereiche sind zuerst „{settings.zone.none}“). Neue Bereiche, die auf „{settings.zone.none}“ bleiben, gehören zur benachbarten mittleren Schaltfläche\r\n"
            L"  ・„Größe der Klickbereiche“ im Reiter „{settings.tab.click}“ macht die Bereiche links/rechts und oben/unten auf einmal schmaler (5 bis 25 %; 19 ist der Standard; das Bild daneben zeigt die Größe)\r\n"
            L"  ・Standard: links/rechts blättern (links = nächste Seite), die Ecken oben links/rechts springen zur letzten/ersten Seite, die Mitte oben/unten wechselt zum vorherigen/nächsten Archiv oder Ordner, die inneren oberen Bereiche führen „{kb.image_only}“ aus und gehen zum übergeordneten Ordner, die untere Reihe öffnet Bücherregal, Verlauf, Miniaturliste und Sterne\r\n"
            L"  ・Mit „{settings.reversepage}“ werden links und rechts für Seiten und für die erste/letzte Seite getauscht\r\n"
            L"  ・Die Aktion jedes Bereichs außer der Mitte können Sie in den Einstellungen im Reiter „{settings.tab.click}“ ändern (Doppelklick in der Mitte schaltet in den Vollbildmodus)\r\n"
            L"  ・Die Tasten in dieser Hilfe sind die Vorgaben. Ändern Sie sie unter \"{settings.tab.shortcuts}\"\r\n"
            L"\r\n"
            L"■ Archive öffnen\r\n"
            L"  ・Unterstützt ZIP-, 7z-, RAR-, TAR- (auch tar.gz usw.), CBZ-, CBR-, CB7-, CBT- und LZH-Archive\r\n"
            L"  ・PDFs und Bild-EPUBs werden wie Archive als Buch geöffnet\r\n"
            L"  ・Bei geöffnetem Archiv wechseln ↑ ↓ zum vorherigen oder nächsten Archiv im selben Ordner\r\n"
            L"  ・Im Vollbild wechseln ↑ ↓ bei einem Ordner zum vorherigen oder nächsten Ordner\r\n"
            L"\r\n"
            L"■ Video und Audio abspielen\r\n"
            L"  ・Drücken Sie Leertaste, um zwischen Wiedergabe und Pause zu wechseln\r\n"
            L"  ・Drücken Sie die Taste \"A\" in der Wiedergabeleiste, um die automatische Wiedergabe ein-/auszuschalten\r\n"
            L"  ・Die Wiederholungstaste der Wiedergabeleiste wechselt zwischen aus, dieser Datei und dem Fortfahren mit dem nächsten Video oder Audio im selben Ordner oder Archiv. Ist „{settings.wrap}“ aktiv, geht es nach dem letzten wieder beim ersten weiter\r\n"
            L"\r\n"
            L"■ Miniaturen im Archiv\r\n"
            L"  ・Beim Öffnen eines Archivs erscheinen seine Bilder zuerst als Miniaturen rechts. Ein Klick zeigt die Seite an\r\n"
            L"  ・Beim Betrachten einer Seite kehren Sie mit „{kb.nav_up}\" (Alt+↑) zu den Miniaturen zurück\r\n"
            L"  ・Das Mausrad bei gedrückter Radtaste drehen oder Strg+Mausrad ändert die Miniaturgröße\r\n"
            L"  ・Eine Schaltfläche in der Symbolleiste des Betrachters schaltet „{settings.archivelist}\" um\r\n"
            L"\r\n"
            L"■ Mausgesten\r\n"
            L"  ・Über dem Betrachter und der Miniaturliste rechts die rechte Taste gedrückt halten, bewegen und loslassen\r\n"
            L"  ・← {kb.nav_back}　→ {kb.nav_forward}　↑ {kb.prev_archive}　↓ {kb.next_archive}　↑↓ {kb.nav_up}　↓← {kb.last_page}　↓→ {kb.first_page}\r\n"
            L"  ・Esc oder ein Linksklick während des Zeichnens bricht ab\r\n"
            L"  ・Im Tab „{settings.tab.gesture}\" der Einstellungen lassen sich Gesten ändern oder auch mit der linken Taste zeichnen\r\n"},
        {L"help.text.view",
            L"■ Doppelseitenansicht\r\n"
            L"  ・Im Automatikmodus werden Hochformatbilder doppelseitig, Querformatbilder einzeln angezeigt\r\n"
            L"  ・Drücken Sie 1 für Einzeln, 2 für Doppelt, 3 für Automatisch\r\n"
            L"  ・{kb.binding} (B): {kb.bind_ltr} / {kb.bind_rtl}\r\n"
            L"\r\n"
            L"■ Zoom (Vergrößern / Verkleinern)\r\n"
            L"  ・Halten Sie Strg und verwenden Sie das Mausrad für stufenloses Zoomen\r\n"
            L"  ・Sie können auch stufenlos zoomen, indem Sie das Mausrad gedrückt halten und drehen\r\n"
            L"  ・Strg+0 setzt den Zoom auf 100 % zurück. Für die tatsächliche Größe: \"{kb.original}\"\r\n"
            L"  ・Die Schloss-Schaltfläche neben dem Zoomwert schaltet „{settings.keepzoom}“ um (Rechtsklick auf den Zoomwert ebenso)\r\n"
            L"\r\n"
            L"■ Drehung\r\n"
            L"  ・Drehen Sie Bilder mit der Symbolleisten-Schaltfläche oder Strg+R\r\n"
            L"  ・Die Drehung bleibt beim Seitenwechsel im selben Buch oder Ordner erhalten (abschaltbar mit „{settings.keeprotation}“ in den Einstellungen). Bei zwei angezeigten Seiten ist Drehen nicht möglich\r\n"
            L"\r\n"
            L"■ Vollbild\r\n"
            L"  ・Drücken Sie F11, um den Vollbildmodus umzuschalten\r\n"
            L"  ・Drücken Sie Esc, um zur normalen Ansicht zurückzukehren\r\n"
            L"  ・{menu.simple_mode} (X): blendet die Leisten aus, nur die Seitenleiste bleibt\r\n"
            L"  ・Die Schaltfläche rechts in der Navigationsleiste, ein Fenster mit unterem Bereich, blendet nur die Dateiliste aus und erweitert den Baum bis nach unten. Ein weiterer Klick holt sie zurück. Blättern geht weiterhin\r\n"
            L"  ・Die Schaltfläche daneben, ein Fenster mit oberem Bereich, blendet nur die Betrachter-Leiste aus. Ein weiterer Klick holt sie zurück\r\n"
            L"  ・Ein Doppelklick schaltet ebenfalls in den Vollbildmodus (in Bereichen mit zugewiesener Aktion wird diese ausgeführt; standardmäßig schaltet nur die Mitte in den Vollbildmodus)\r\n"
            L"\r\n"
            L"■ Leisten\r\n"
            L"  ・Unter „{settings.display}\" in den Einstellungen lassen sich Adressleiste und Statusleiste ausblenden\r\n"
            L"  ・Die Adressleiste (dort kann man einen Pfad eingeben, um dorthin zu springen) ist anfangs ausgeblendet. Schalten Sie „{settings.showaddress}“ ein, um sie zu zeigen\r\n"
            L"  ・Mit „{settings.autohidetoolbar}\" an derselben Stelle erscheint die Leiste nur, wenn der Cursor ganz oben im rechten Bereich ist; das Bild füllt dann den ganzen Bereich\r\n"
            L"\r\n"
            L"■ Seitenanzeige\r\n"
            L"  ・Bewegen Sie den Cursor an den unteren Rand des Betrachters, um eine Seitenanzeige einzublenden. Klicken oder ziehen Sie, um zu einer Seite zu springen; ein kleines Vorschaubild und die Seitenzahl erscheinen\r\n"
            L"  ・Ausschalten mit „{settings.pagegauge}“ im Reiter „{settings.display}“ der Einstellungen\r\n"
            L"  ・Mit „{settings.pagegaugealways}“ bleibt unter dem Bild immer eine schmale Leiste mit der Seitenzahl sichtbar. Das Bild wird darüber eingepasst und nicht verdeckt. Bei Videos und bei nur einem Bild erscheint sie nicht\r\n"
            L"\r\n"
            L"■ Cursor ausblenden\r\n"
            L"  ・Wird die Maus 3 Sekunden lang nicht über dem Bild bewegt, verschwinden der Cursor und der Hinweis auf den Klickbereich. Beim Bewegen erscheinen sie wieder. Klicks und Mausrad funktionieren auch bei ausgeblendetem Cursor\r\n"
            L"  ・Ausschalten mit „{settings.hidecursor}“ im Reiter „{settings.display}“ der Einstellungen\r\n"
            L"\r\n"
            L"■ Touch\r\n"
            L"  ・Mit zwei Fingern zoomen, seitlich wischen für die vorherige/nächste Seite, im vergrößerten Bild ziehen zum Verschieben\r\n"
            L"\r\n"
            L"■ Automatisch blättern\r\n"
            L"  ・Mit der Wiedergabe-Schaltfläche in der Betrachter-Leiste oder der Taste A starten und stoppen. Rechtsklick auf die Schaltfläche wählt das Intervall (1 bis 60 Sekunden)\r\n"
            L"  ・Mit „Zufällig“ im Menü wird jedes Mal eine zufällige Seite aus dem aktuellen Ordner oder Archiv gezeigt (Wiederholungen sind möglich, es hält nicht an). Beim Umblättern von Hand bleibt die normale Reihenfolge\r\n"
            L"  ・Wenn Sie selbst blättern, läuft es weiter und die Wartezeit beginnt neu. Am Ende eines Buches gilt „{settings.wrap}“ (aus: es stoppt)\r\n"
            L"  ・Auf Video- und Audioseiten und während eine Miniaturliste angezeigt wird, wartet es\r\n"
            L"\r\n"
            L"■ {corr.title}\r\n"
            L"  ・Drücken Sie E oder in den Einstellungen im Reiter „{settings.display}“ bei „{corr.title}“ auf „{settings.correction.open}“, um das Fenster zu öffnen. Sie können dabei weiterblättern, Änderungen sind sofort sichtbar. Die Originaldateien bleiben unverändert\r\n"
            L"  ・Wählen Sie die passendste „{corr.preset}“ und passen Sie sie mit den Reglern an. Ein Rechtsklick auf einen Regler stellt den Anfangswert wieder her. Mit „{corr.save}“ behalten Sie eigene Einstellungen\r\n"
            L"  ・Umschalt+E schaltet die Korrektur ein und aus. Mit „{corr.own}“ werden die Werte dieses Buchs getrennt gemerkt\r\n"
            L"  ・Die Schaltfläche in der Leiste ist anfangs ausgeblendet (beim Bearbeiten der Leiste einblendbar). Videos und Miniaturansichten sind nicht betroffen\r\n"
            L"\r\n"
            L"■ {settings.aiupscale}\r\n"
            L"  ・Die KI heißt „waifu2x“. Sie wurde mit vielen Illustrationen trainiert, zeichnet das Bild in doppelter Breite und Höhe neu, schärft verschwommene Linien und Texte und entfernt JPEG-Rauschen. Sie ist für Manga und Illustrationen gedacht; bei Fotos können feine Strukturen verloren gehen\r\n"
            L"  ・Wirkt nur bei Bildern, die größer als im Original angezeigt werden. Für kleine Bilder schalten Sie „{settings.enlarge}“ ein oder zoomen Sie hinein. Bilder, die größer als der Bildschirm sind, werden verkleinert angezeigt und ändern sich nicht\r\n"
            L"  ・Zuerst erscheint das normale Bild und wird ersetzt, sobald das Ergebnis fertig ist. Die Berechnung läuft auf der GPU dieses PCs, nichts wird ins Internet gesendet. Eine Vulkan-fähige GPU ist nötig. Die Originaldateien bleiben unverändert\r\n"
            L"  ・Wirkt nicht bei PDFs, Videos, animierten Bildern, Bildern mit Transparenz und Bildern über etwa 4,2 Megapixel. Weisen Sie in den Einstellungen unter „{settings.tab.shortcuts}“ eine Taste zu, um zu vergleichen\r\n"
            L"\r\n"
            L"■ Betrachter lösen / zurückholen\r\n"
            L"  ・Mit der Schaltfläche ganz rechts in der Betrachter-Leiste lässt sich der Betrachter in ein eigenes Fenster lösen. Schließen Sie das Fenster, um ihn zurückzuholen. In diesem Fenster erscheint die Leiste nur, wenn der Mauszeiger oben ist. Mit „{settings.detachedtoolbar}“ im Reiter „{settings.display}“ der Einstellungen bleibt sie immer sichtbar (außer bei Videos und im Vollbild)\r\n"},
        {L"help.text.tree",
            L"■ Vier Modi\r\n"
            L"  ・Normalmodus: Zeigt Favoriten, häufig verwendete Ordner und Laufwerke\r\n"
            L"  ・Regalmodus: Zeigt nur die Archive und Ordner, die Sie registriert haben\r\n"
            L"    Sie können Regale erstellen, um sie zu organisieren\r\n"
            L"  ・Verlaufsmodus: Listet geöffnete Archive, Videos und Audiodateien auf, neueste zuerst\r\n"
            L"  ・★-Modus: Zeigt Bewertetes, nach Sternen gruppiert\r\n"
            L"  ・Im einfachen Modus schalten die kleinen Schaltflächen über dem Baum um, öffnen die Einstellungen und können die Viewer-Symbolleiste anzeigen\r\n"
            L"  ・Im einfachen Modus mit ausgeblendeter Seitenleiste lässt sich auch die kleine Schaltflächenzeile ausblenden (Einstellungen). Sie erscheint, wenn der Mauszeiger an den oberen Fensterrand fährt\r\n"
            L"  ・⤒ {ui.treetop}　○ {ui.treereveal}　⤓ {ui.treebottom}\r\n"
            L"\r\n"
            L"■ Favoriten\r\n"
            L"  ・Rechtsklick auf einen Ordner oder ein Archiv, dann \"{ctx.addfav}\"\r\n"
            L"  ・Zum Entfernen: Rechtsklick, \"{ctx.removefav}\" (die Datei bleibt erhalten)\r\n"
            L"\r\n"
            L"■ Regal\r\n"
            L"  ・Rechtsklick, \"{ctx.addshelf}\", um ein Element in ein Regal aufzunehmen\r\n"
            L"  ・Rechtsklick auf einen Ordner, \"{ctx.shelfascat}\", um\r\n"
            L"    enthaltene Ordner, Archive und Bilder auf einmal aufzunehmen\r\n"
            L"  ・Ein so erstelltes Regal folgt dem Ordner: Ändert sich sein Inhalt, wird das Regal beim nächsten Anzeigen angepasst\r\n"
            L"\r\n"
            L"■ Sternebewertung (1–5)\r\n"
            L"  ・Zeigen Sie auf die fünf Sterne der Viewer-Leiste und klicken Sie, um das angezeigte Buch oder Bild zu bewerten. Ein erneuter Klick auf dieselbe Zahl entfernt die Bewertung (auch mit Strg+1 bis 5 oder Rechtsklick, „{ctx.rate}“)\r\n"
            L"  ・Die ★-Schaltfläche der Navigationsleiste zeigt die ★-Ansicht: wie das Bücherregal, mit einem Regal für jede Sternezahl. Ein Klick öffnet das Element an seinem Ort. Bei Archiven und PDFs gilt die Bewertung für das ganze Archiv\r\n"
            L"  ・Ausschalten mit „{settings.starrating}“ im Reiter „{settings.display}“ der Einstellungen. Die Bewertungen bleiben erhalten\r\n"
            L"\r\n"
            L"■ NAS und andere PCs (Netzwerk)\r\n"
            L"  ・Unter den Laufwerken im Baum zeigt „{tree.network}“ die NAS-Geräte und PCs in Ihrem Netzwerk (es kann etwa 30 Sekunden dauern, bis alle gefunden sind)\r\n"
            L"  ・Fehlt Ihr Gerät, klicken Sie auf „{net.add}“ und geben Sie den Namen oder die IP-Adresse ein. Zum Entfernen: Rechtsklick und „{net.remove}“\r\n"
            L"  ・Ist ein Passwort nötig, fragt Windows danach. In den Einstellungen von karikari wird es nicht gespeichert\r\n"
            L"  ・Erscheint „{net.offline}“, klappen Sie den Eintrag zu und wieder auf, um es erneut zu versuchen\r\n"
            L"\r\n"
            L"■ Baum filtern\r\n"
            L"  ・Geben Sie Text in das Feld in der Kopfzeile ein, um nur Einträge zu behalten, deren Name ihn enthält\r\n"
            L"  ・Normalmodus: Sucht in geöffneten Ordnern (nicht in geschlossenen)\r\n"
            L"  ・Regalmodus: Sucht in allen Regalen und den Büchern darin\r\n"
            L"  ・Treffer werden fett angezeigt. Leeren Sie das Feld, um zurückzukehren\r\n"
            L"  ・Beim Wechsel des Modus wird das Feld geleert\r\n"},
        {L"help.text.file",
            L"■ Dateiliste\r\n"
            L"  ・Verwenden Sie die oberen Schaltflächen, um zwischen Listen- und Rasteransicht (Miniaturbilder) zu wechseln\r\n"
            L"  ・In der Rasteransicht ändern Sie mit Strg+Mausrad oder durch Drehen des gedrückten Mausrads die Größe der Miniaturbilder\r\n"
            L"  ・{nav.hover} (P): erscheint, wenn der Mauszeiger auf einem Bild oder Archiv ruht\r\n"
            L"\r\n"
            L"■ Umbenennen\r\n"
            L"  ・Wählen Sie eine Datei oder einen Ordner und drücken Sie F2, um den Namen zu bearbeiten\r\n"
            L"\r\n"
            L"■ Dateien löschen\r\n"
            L"  ・Drücken Sie Entf oder verwenden Sie das Kontextmenü zum Löschen\r\n"
            L"  ・Gelöschte Dateien kommen in den Papierkorb. Wo es keinen gibt (z. B. Netzlaufwerke),\r\n"
            L"    wird vor dem endgültigen Löschen nachgefragt\r\n"
            L"\r\n"
            L"■ Dateien filtern\r\n"
            L"  ・Geben Sie Text in das Feld über der Dateiliste ein,\r\n"
            L"    um nur übereinstimmende Dateien anzuzeigen\r\n"
            L"\r\n"
            L"■ In Unterordnern suchen (tiefer Filter)\r\n"
            L"  ・Die Lupen-Schaltfläche rechts neben dem Filterfeld des Baums (Strg+Umschalt+F) lässt das Feld in die Tiefe suchen. Erneut drücken stellt es zurück\r\n"
            L"  ・Einen Teil des Namens eingeben und Enter drücken: alle Ordner unter dem im Baum gewählten Ordner werden durchsucht (nicht in Archiven)\r\n"
            L"  ・Der Baum zeigt dann nur den Weg zu diesem Ordner und die passenden Ordner, Archive, Bilder und Videos, fett\r\n"
            L"  ・Ein Klick auf eine Zeile öffnet sie wie im normalen Baum (ein Bild öffnet seinen Ordner und wird angezeigt)\r\n"
            L"  ・Rechtsklick auf einen Ordner und „In diesem Ordner suchen…“ sucht von dort aus\r\n"
            L"  ・Durch Leerzeichen getrennte Wörter müssen alle im Namen stehen. Esc hält an; ein leeres Feld stellt den Baum wieder her\r\n"},
        {L"help.text.settings",
            L"  ・Sprache und Design ({settings.theme.light} / {settings.theme.dark}) wechseln sofort bei der Auswahl\r\n"
            L"    und werden mit \"{settings.ok}\" gespeichert\r\n"
            L"  ・Andere Einstellungen werden mit \"{settings.ok}\" übernommen\r\n"
            L"\r\n"
            L"■ Tastenkombinationen ändern\r\n"
            L"  ・Passen Sie alle Tasten im Tab \"{settings.tab.shortcuts}\" der Einstellungen an\r\n"
            L"  ・Sie können einer Aktion mehrere Tasten zuweisen\r\n"
            L"  ・Auch Maustasten, Mausrad, F13-F24 und Medientasten können zugewiesen werden\r\n"
            L"\r\n"
            L"■ Mausgesten ändern\r\n"
            L"  ・Im Tab „{settings.tab.gesture}\" Gesten hinzufügen, ändern und entfernen. Zeichnen oder die Pfeilschaltflächen nutzen\r\n"
            L"  ・Außerdem wählbar: die Taste (rechts oder links), ob die Spur angezeigt wird, und ihre Farbe\r\n"
            L"  ・Das Kontextmenü im rechten Bereich (Betrachter und Liste) ist anfangs aus. In diesem Tab lässt es sich einschalten\r\n"
            L"\r\n"
            L"■ Schaltflächen der Leisten auswählen und anordnen\r\n"
            L"  ・Klicken Sie im Reiter „{settings.display}“ bei „{settings.toolbarbuttons}“ auf „{toolbar.edit}“. Die Einstellungen werden gespeichert und geschlossen, und die Bearbeitung beginnt\r\n"
            L"  ・Ziehen Sie Schaltflächen, um sie zu verschieben. Ein Rechtsklick auf eine Leiste blendet sie ein oder aus (dort finden Sie auch „{toolbar.reset}“)\r\n"
            L"  ・Zum Beenden klicken Sie auf „{toolbar.done}“ oder drücken Esc\r\n"},
    };
}

static void LoadRu()
{
    g_strings = {
        {L"tree.desktop",    L"Рабочий стол"},
        {L"tree.downloads",  L"Загрузки"},
        {L"tree.documents",  L"Документы"},
        {L"tree.pictures",   L"Изображения"},
        {L"tree.videos",     L"Видео"},
        {L"tree.music",      L"Музыка"},
        {L"tree.localdisk",  L"Локальный диск"},
        {L"tree.network", L"Сеть"},
        {L"net.searching", L"Поиск…"},
        {L"net.none", L"Ничего не найдено"},
        {L"net.add", L"Добавить NAS или общую папку…"},
        {L"net.rescan", L"Искать снова"},
        {L"net.remove", L"Убрать из списка"},
        {L"net.addtitle", L"Добавить NAS или общую папку"},
        {L"net.prompt", L"Имя или IP-адрес NAS (напр. 192.168.1.10)"},
        {L"net.badname", L"Это имя нельзя использовать"},
        {L"net.offline", L"Не удаётся подключиться"},
        {L"net.denied", L"Доступ запрещён"},
        {L"list.name",       L"Имя"},
        {L"list.size",       L"Размер"},
        {L"list.type",       L"Тип"},
        {L"list.date",       L"Дата изменения"},
        {L"list.filter",     L"Фильтр"},
        {L"type.folder",     L"Папка"},
        {L"type.file",       L"Файл"},
        {L"type.jpeg",       L"Изображение JPEG"},
        {L"type.png",        L"Изображение PNG"},
        {L"type.svg",        L"Изображение SVG"},
        {L"type.psd",        L"Изображение PSD"},
        {L"type.gif",        L"Изображение GIF"},
        {L"type.bmp",        L"Изображение BMP"},
        {L"type.webp",       L"Изображение WebP"},
        {L"type.avif",       L"Изображение AVIF"},
        {L"type.tiff",       L"Изображение TIFF"},
        {L"type.ico",        L"Значок"},
        {L"type.zip",        L"Архив ZIP"},
        {L"type.7z",         L"Архив 7z"},
        {L"type.rar",        L"Архив RAR"},
        {L"type.lzh",        L"Архив LZH"},
        {L"type.pdf",        L"Документ PDF"},
        {L"type.epub",       L"Электронная книга EPUB"},
        {L"ctx.fullscreen",      L"Полный экран"},
        {L"ctx.copyimage",       L"Копировать изображение"},
        {L"ctx.copypath",        L"Копировать путь"},
        {L"ctx.copyparentpath",  L"Копировать путь родительской папки"},
        {L"ctx.openassoc",       L"Открыть приложением по умолчанию"},
        {L"ctx.explorer",        L"Показать в Проводнике"},
        {L"ctx.addfav",          L"Добавить в избранное"},
        {L"ctx.removefav",       L"Удалить из избранного"},
        {L"ctx.removehistory",   L"Удалить из истории"},
        {L"ui.stars",          L"Избранное ★"},
        {L"settings.toolbarbuttons", L"Изменить кнопки вверху экрана"},
        {L"toolbar.edit", L"Изменить..."},
        {L"corr.title", L"Коррекция изображения"},
        {L"corr.on", L"Применять коррекцию"},
        {L"corr.own", L"Отдельные настройки для этой книги"},
        {L"corr.preset", L"Набор"},
        {L"corr.preset.custom", L"(Вручную)"},
        {L"corr.preset.none", L"Без коррекции"},
        {L"corr.preset.line", L"Чётче бледные линии"},
        {L"corr.preset.yellow", L"Пожелтевшая книга"},
        {L"corr.preset.dark", L"Тёмный скан"},
        {L"corr.preset.night", L"Чтение ночью"},
        {L"corr.save", L"Сохранить..."},
        {L"corr.savename", L"Название набора"},
        {L"corr.delete", L"Удалить"},
        {L"corr.tab.basic", L"Основные"},
        {L"corr.tab.color", L"Цвет"},
        {L"corr.tab.tone", L"Тона"},
        {L"corr.tab.edge", L"Контуры"},
        {L"corr.auto", L"Авто"},
        {L"corr.brightness", L"Яркость"},
        {L"corr.contrast", L"Контраст"},
        {L"corr.sharpen", L"Резкость"},
        {L"corr.gray", L"Чёрно-белое"},
        {L"corr.tone", L"Цвет"},
        {L"corr.tone.color", L"Как есть"},
        {L"corr.tone.gray", L"Чёрно-белое"},
        {L"corr.tone.sepia", L"Сепия"},
        {L"corr.paper", L"Убрать желтизну"},
        {L"corr.temperature", L"Температура"},
        {L"corr.saturation", L"Насыщенность"},
        {L"corr.invert", L"Инвертировать светлое и тёмное"},
        {L"corr.gamma", L"Гамма"},
        {L"corr.inblack", L"Чёрный на входе"},
        {L"corr.inwhite", L"Белый на входе"},
        {L"corr.outblack", L"Чёрный на выходе"},
        {L"corr.outwhite", L"Белый на выходе"},
        {L"corr.curve", L"Тоновая кривая"},
        {L"corr.ch.all", L"Все"},
        {L"corr.ch.red", L"Красный"},
        {L"corr.ch.green", L"Зелёный"},
        {L"corr.ch.blue", L"Синий"},
        {L"corr.curvereset", L"Сбросить кривую"},
        {L"corr.curvenote", L"Щёлкните линию, чтобы добавить точку, и перетащите её. Правый щелчок по точке удаляет её. Серая фигура показывает распределение яркости на текущей странице"},
        {L"corr.radius", L"Радиус"},
        {L"corr.threshold", L"Порог"},
        {L"corr.blur", L"Размытие"},
        {L"corr.compare", L"Удерживать: оригинал"},
        {L"corr.reset", L"Сбросить"},
        {L"corr.close", L"Закрыть"},
        {L"settings.correction.open", L"Открыть..."},
        {L"kb.correction", L"Окно коррекции изображения"},
        {L"kb.correction_toggle", L"Коррекция изображения вкл/выкл"},
        {L"settings.toolbarbuttons.note", L"Можно скрыть ненужные кнопки или поменять их порядок. Это окно закроется (изменения сохранятся), а на экране появится подсказка"},
        {L"settings.correction.note", L"Делает бледные линии, пожелтевшие страницы и тёмные сканы разборчивее. Исходные файлы не меняются"},
        {L"toolbar.help.title", L"Правка кнопок панелей"},
        {L"toolbar.help", L"• Переместить: перетащите кнопку левой кнопкой мыши (на любую сторону)\n• Скрыть / показать: щёлкните панель правой кнопкой и измените отметки\n• Вернуть всё: «Вернуть кнопки по умолчанию» в меню правого щелчка\n\nКогда закончите, нажмите кнопку ниже или клавишу Esc"},
        {L"toolbar.done", L"Закончить правку"},
        {L"toolbar.zoomnumber", L"Масштаб в процентах"},
        {L"toolbar.pagenumber", L"Номер страницы"},
        {L"toolbar.reset", L"Вернуть кнопки по умолчанию"},
        {L"toolbar.arrangetip", L"Перетащите, чтобы переставить; правый щелчок — показать или скрыть (Esc — закончить)"},
        {L"viewer.detach",     L"Открепить окно просмотра в отдельное окно"},
        {L"viewer.attach",     L"Вернуть окно просмотра в главное окно"},
        {L"ctx.removestar",    L"Снять звезду"},
        {L"stars.unrated", L"Без оценки"},
        {L"ctx.rate", L"Оценить"},
        {L"ctx.rateclear", L"Убрать оценку"},
        {L"status.ratingRemoved", L"Оценка убрана"},
        {L"stars.empty",       L"Пока ничего нет (ставьте оценки звёздами над просмотрщиком)"},
        {L"history.empty",     L"История пока пуста"},
        {L"dlg.starsclear",    L"Снять все звёзды?"},
        {L"ctx.removemissingstars", L"Снять ненайденные звёзды (%d)"},
        {L"dlg.removemissingstars", L"Снять звёзды (%d), файлы которых не найдены?"},
        {L"shelf.empty",         L"На этой полке пока нет книг"},
        {L"shelf.books",         L"книг: %d"},
        {L"folder.empty",        L"Эта папка пуста"},
        {L"shelf.none",          L"Полок пока нет"},
        {L"ctx.rename",          L"Переименовать"},
        {L"ctx.delete",          L"Удалить"},
        {L"ctx.properties",      L"Свойства"},
        {L"open.media", L"Изображения, архивы, видео и аудио"},
        {L"open.all", L"Все файлы"},
        {L"dlg.confirm",    L"Подтверждение"},
        {L"dlg.delete",     L"Удалить «%s»?"},
        {L"dlg.settings",   L"Настройки"},
        {L"status.cantplay",     L"Воспроизведение невозможно (поместите libmpv-2.dll)"},
        {L"status.cantopen",     L"Не удаётся открыть архив (7z.dll не найден)"},
        {L"notice.extract",      L"Перед запуском полностью распакуйте zip-архив.\n\nПри запуске прямо из zip необходимые файлы не загружаются: архивы и видео не открываются, а настройки не сохраняются."},
        {L"notice.missing",      L"Не удалось загрузить необходимый файл. Архивы не открываются.\nПоместите его в ту же папку, что и karikari.exe."},
        {L"status.loading",      L"Загрузка..."},
        {L"status.loadfailed", L"Не удалось загрузить изображение (повреждено или не поддерживается)"},
        {L"status.encrypted", L"Архивы с паролем не поддерживаются"},
        {L"status.nofiles", L"Нет файлов для показа"},
        {L"status.notfound", L"Файл не найден"},
        {L"viewer.zone.prevpage", L"Предыдущая страница"},
        {L"viewer.zone.nextpage", L"Следующая страница"},
        {L"viewer.zone.prevbook", L"Предыдущий архив"},
        {L"viewer.zone.nextbook", L"Следующий архив"},
        {L"viewer.zone.prevfolder", L"Предыдущая папка"},
        {L"viewer.zone.nextfolder", L"Следующая папка"},
        {L"status.nospace", L"Недостаточно места на диске, чтобы открыть вложенный архив"},
        {L"nav.history",    L"История"},
        {L"nav.favorites",  L"Избранное"},
        {L"ui.folder",      L"Папка"},
        {L"ui.treetop",     L"В начало"},
        {L"ui.treebottom",  L"В конец"},
        {L"ui.treereveal",  L"Показать текущее расположение"},
        {L"ui.address",     L" Адрес(A)"},
        {L"ui.bookshelf",   L"Книжная полка"},
        {L"ui.history",     L"История"},
        {L"ui.settings",    L"Настройки"},
        {L"ui.help",        L"Справка"},
        {L"nav.back",       L"Назад"},
        {L"nav.forward",    L"Вперёд"},
        {L"nav.up",         L"Вверх"},
        {L"nav.simple_viewertb", L"Показать панель просмотрщика (простой режим)"},
        {L"nav.refresh",    L"Обновить"},
        {L"nav.list",       L"Список"},
        {L"nav.grid",       L"Сетка"},
        {L"nav.hover",      L"Предпросмотр"},
        {L"nav.toggle_bars", L"Скрыть панели"},
        {L"nav.toggle_sidebar", L"Скрыть боковую панель"},
        {L"nav.toggle_viewertb", L"Скрыть панель просмотра"},
        {L"nav.toggle_navbar", L"Скрыть навигационную панель"},
        {L"nav.toggle_addressbar", L"Показать/скрыть адресную строку"},
        {L"menu.open",        L"Открыть..."},
        {L"menu.open_folder", L"Открыть папку..."},
        {L"menu.simple_mode", L"Простой режим"},
        {L"kb.fit_window",  L"По размеру окна"},
        {L"kb.fit_width",   L"По ширине"},
        {L"kb.fit_height",  L"По высоте"},
        {L"kb.original",    L"Исходный размер"},
        {L"kb.zoom_in",     L"Увеличить"},
        {L"kb.zoom_out",    L"Уменьшить"},
        {L"kb.view_auto",   L"Авто"},
        {L"kb.view_single", L"Одна страница"},
        {L"kb.view_spread", L"Разворот"},
        {L"kb.binding",     L"Направление переплёта"},
        {L"kb.rotate",      L"Повернуть по ч.с."},
        {L"kb.prev_page",      L"Предыдущая страница"},
        {L"kb.next_page",      L"Следующая страница"},
        {L"kb.first_page",     L"Первая страница"},
        {L"kb.last_page",      L"Последняя страница"},
        {L"kb.prev_archive",   L"Предыдущий архив"},
        {L"kb.next_archive",   L"Следующий архив"},
        {L"kb.nav_back",       L"Назад"},
        {L"kb.nav_forward",    L"Вперёд"},
        {L"kb.nav_up",         L"Родительская папка"},
        {L"kb.open_item",      L"Открыть/Развернуть"},
        {L"kb.fullscreen",     L"Полный экран"},
        {L"kb.zoom_reset",     L"Сбросить масштаб"},
        {L"kb.copy_image",     L"Копировать изображение"},
        {L"kb.rotate_ccw",     L"Повернуть против ч.с."},
        {L"kb.rename",         L"Переименовать"},
        {L"kb.delete_file",    L"Удалить файл"},
        {L"kb.play_pause",     L"Воспр./Пауза"},
        {L"kb.refresh",        L"Обновить"},
        {L"kb.help",           L"Справка"},
        {L"kb.escape",         L"Выйти из полного экрана"},
        {L"kb.bookshelf",      L"Переключить книжную полку"},
        {L"kb.history",        L"Переключить историю"},
        {L"kb.stars",         L"Переключить избранное ★"},
        {L"kb.keep_zoom",     L"Сохранять масштаб"},
        {L"kb.simple_viewer_toolbar", L"Показать панель просмотрщика (простой режим)"},
        {L"kb.list_view",      L"Список"},
        {L"kb.grid_view",      L"Сетка"},
        {L"kb.hover_preview",  L"Предпросмотр при наведении"},
        {L"kb.settings",       L"Настройки"},
        {L"kb.view_cycle",     L"Переключить режим просмотра"},
        {L"kb.image_only",    L"Только изображение (простой режим + скрыть боковую панель)"},
        {L"kb.page_list",     L"Список миниатюр"},
        {L"kb.search",     L"Глубокий фильтр"},
        {L"ui.search",     L"Глубокий фильтр (поиск во вложенных папках)"},
        {L"search.cue",     L"Искать в «%s»…"},
        {L"search.running",     L"Поиск…"},
        {L"search.count",     L"найдено: %d"},
        {L"search.limit",     L"найдено: %d (предел)"},
        {L"ctx.searchhere",     L"Искать в этой папке…"},
        {L"kb.slideshow",     L"Автолистание"},
        {L"kb.detach_viewer",  L"Открепить / вернуть просмотр"},
        {L"kb.rate_1", L"Оценка: 1"},
        {L"kb.rate_2", L"Оценка: 2"},
        {L"kb.rate_3", L"Оценка: 3"},
        {L"kb.rate_4", L"Оценка: 4"},
        {L"kb.rate_5", L"Оценка: 5"},
        {L"kb.slideshow_shuffle",     L"Случайное автоперелистывание"},
        {L"slideshow.shuffle",     L"Случайный порядок"},
        {L"slideshow.interval",     L"Интервал автолистания"},
        {L"slideshow.seconds",     L"%d с"},
        {L"slideshow.second1",     L"%d с"},
        {L"slideshow.tip",     L"Щелчок правой кнопкой — выбор интервала"},
        {L"kb.bind_ltr",       L"Левый переплёт"},
        {L"kb.bind_rtl",       L"Правый переплёт"},
        {L"ctx.addshelf",       L"Добавить на книжную полку"},
        {L"ctx.removeshelf",    L"Убрать с книжной полки"},
        {L"ctx.newshelf",       L"Создать новую полку..."},
        {L"ctx.shelfascat",     L"Добавить папку как полку"},
        {L"ctx.shelfname",      L"Создать новую полку"},
        {L"ctx.shelfprompt",    L"Введите название полки:"},
        {L"ctx.deleteshelf",    L"Удалить эту полку"},
        {L"sort.asc",           L"По возрастанию"},
        {L"sort.desc",          L"По убыванию"},
        {L"ui.clearall",        L"Удалить всё"},
        {L"ui.renamethis",      L"Переименовать"},
        {L"ui.filter",          L"Фильтр..."},
        {L"edit.undo", L"Отменить"},
        {L"edit.cut", L"Вырезать"},
        {L"edit.copy", L"Копировать"},
        {L"edit.paste", L"Вставить"},
        {L"edit.delete", L"Удалить"},
        {L"edit.selectall", L"Выделить всё"},
        {L"drive.network",      L"Сетевой диск"},
        {L"drive.removable",    L"Съёмный диск"},
        {L"drive.cdrom",        L"CD/DVD-дисковод"},
        {L"drive.local",        L"Локальный диск"},
        {L"media.repeat.off",   L"Повтор: выкл."},
        {L"media.repeat.one",   L"Повтор: этот файл"},
        {L"media.repeat.next",  L"Повтор: продолжать со следующего видео или аудио"},
        {L"media.autoplay",     L"Автовоспроизведение"},
        {L"media.speed",        L"Скорость воспроизведения"},
        {L"media.volume",       L"Громкость"},
        {L"dlg.bookshelfclear", L"Удалить все записи книжной полки?"},
        {L"dlg.shelfdelete", L"Удалить эту полку? (Сами файлы не удаляются.)"},
        {L"dlg.historyclear",   L"Очистить всю историю?"},
        {L"group.today",        L"Сегодня"},
        {L"group.yesterday",    L"Вчера"},
        {L"group.thisweek",     L"На этой неделе"},
        {L"group.lastweek",     L"На прошлой неделе"},
        {L"group.older",        L"Ранее"},
        // Диалог настроек
        {L"settings.tab.general",   L"Общие"},
        {L"settings.tab.shortcuts", L"Горячие клавиши"},
        {L"settings.nav",           L"Навигация"},
        {L"settings.wrap",          L"Зациклить на краях"},
        {L"settings.spreadfirst",   L"Первая страница отдельно"},
        {L"settings.spreadfirst.note", L"В режиме разворота только первая страница (обложка) показывается отдельно"},
        {L"settings.reversepage",   L"Справа — следующая страница (кнопки страниц и щелчки слева/справа по экрану)"},
        {L"settings.clickzones",    L"Управление щелчками по изображению"},
        {L"settings.zonemore", L"Больше областей (20 по краям)"},
        {L"settings.gesture",      L"Жесты мышью"},
        {L"settings.gesturetrail", L"Показывать след жеста"},
        {L"settings.gesturecolor", L"Цвет следа"},
        {L"settings.gesturecolor.orange", L"Оранжевый"},
        {L"settings.gesturecolor.green", L"Зелёный"},
        {L"settings.gesturecolor.cyan", L"Голубой"},
        {L"settings.gesturecolor.red", L"Красный"},
        {L"settings.gesturecolor.yellow", L"Жёлтый"},
        {L"settings.gesturecolor.system", L"Цвет акцента Windows"},
        {L"settings.viewermenu", L"Показывать контекстное меню справа (просмотр и список)"},
        {L"settings.gesturebutton", L"Кнопка жестов"},
        {L"settings.gesturebutton.right", L"Правая кнопка"},
        {L"settings.gesturebutton.left", L"Левая кнопка (только просмотр)"},
        {L"settings.gesturebutton.both", L"Правая и левая (левая только в просмотре)"},
        {L"settings.tab.gesture", L"Жесты мышью"},
        {L"settings.tab.click", L"Щелчки по экрану"},
        {L"settings.zone.none", L"Нет"},
        {L"settings.zone.help", L"Изображение разделено на области; выберите действие левого щелчка для каждой области, кроме центра. В центре двойной щелчок переключает полноэкранный режим, а перетаскивание сдвигает изображение."},
        {L"settings.zone.edge", L"Размер областей щелчка (%). Чем меньше значение, тем уже области слева/справа и сверху/снизу и тем больше центр, который ничего не делает"},
        {L"settings.zone.prevbook", L"Предыдущий архив / папка"},
        {L"settings.zone.nextbook", L"Следующий архив / папка"},
        {L"settings.gesture.add", L"Добавить"},
        {L"settings.gesture.edit", L"Изменить"},
        {L"settings.gesture.remove", L"Удалить"},
        {L"settings.gesture.reset", L"Сбросить жесты"},
        {L"settings.gesture.draw", L"Нарисуйте здесь, удерживая кнопку мыши"},
        {L"settings.gesture.clear", L"Очистить"},
        {L"settings.gesture.title", L"Изменение жеста"},
        {L"settings.gesture.limit", L"Не более 4 штрихов. Одно направление нельзя рисовать дважды подряд"},
        {L"settings.fileload",      L"Загрузка файлов"},
        {L"settings.recursive",     L"Показать подпапки"},
        {L"settings.recursive.note", L"При открытии папки изображения из её подпапок тоже показываются в списке"},
        {L"settings.media",         L"Медиа"},
        {L"settings.autoplay",      L"Автовоспроизведение"},
        {L"settings.perf",          L"Производительность"},
        {L"settings.memsection",    L"Память"},
        {L"settings.cache",         L"Лимит кэша"},
        {L"settings.cache.note", L"Предел памяти для хранения заранее загруженных изображений. Чем больше, тем быстрее возврат к прежним страницам"},
        {L"settings.thumbdisksection", L"Сохранение миниатюр"},
        {L"settings.thumbdisk",     L"Сохранять обложки архивов и папок на диск (потом откроются быстрее)"},
        {L"settings.thumbdiskmb",   L"Лимит (МБ)"},
        {L"settings.thumbdiskused", L"Занято: %s"},
        {L"settings.thumbdiskclear",L"Удалить сохранённые миниатюры"},
        {L"settings.thumbdisknote",  L"При превышении лимита автоматически удаляются давно не использованные."},
        {L"settings.thumbdiskclearconfirm", L"Удалить все сохранённые миниатюры (%s)?\n\nИсходные изображения и архивы не удаляются.\nМиниатюры будут созданы заново при следующем показе (это займёт чуть больше времени)."},
        {L"settings.display",       L"Отображение"},
        {L"settings.uisection", L"Интерфейс"},
        {L"settings.enlarge",       L"Увеличивать маленькие изображения в режиме «По размеру окна»"},
        {L"settings.archivelist",   L"Показывать миниатюры при открытии архива"},
        {L"settings.keepzoom",      L"Сохранять масштаб при смене страницы (следующая — с начала чтения)"},
        {L"settings.keeprotation",  L"Сохранять поворот в пределах одной книги или папки"},
        {L"settings.theme", L"Тема"},
        {L"settings.theme.light", L"Светлая"},
        {L"settings.theme.dark", L"Тёмная"},
        {L"settings.checkupdate", L"Проверять обновления при запуске"},
        {L"settings.language", L"Язык"},
        {L"settings.updates", L"Обновления"},
        {L"notice.openfail", L"Не удалось открыть браузер. Откройте эту страницу:"},
        {L"notice.copyurl", L"Копировать URL"},
        {L"settings.threshold",     L"Портрет до (ширина/высота)"},
        {L"settings.threshold.note", L"В режиме «Авто» страницы, у которых ширина ÷ высота не больше этого значения, считаются вертикальными и показываются по две"},
        {L"settings.thumbsize",     L"Размер миниатюр"},
        {L"settings.thumbsize.note", L"Размер изображений в режиме сетки (список миниатюр)"},
        {L"settings.previewsize",   L"Размер предпросмотра"},
        {L"settings.previewsize.note", L"Когда предпросмотр включён на панели навигации, — размер предпросмотра при наведении курсора на изображение или архив в дереве или списках"},
        {L"settings.fontsize",      L"Размер шрифта"},
        {L"settings.fontsize.note", L"Размер текста слева и внизу: дерево, список файлов, история, строка состояния и т. д."},
        {L"settings.navbarscale",      L"Размер кнопок панели навигации (%)"},
        {L"settings.navbarscale.note", L"Размер кнопок в верхнем ряду (назад, вперёд, книжная полка, настройки и т. д.). От 50 до 100; 100 — исходный размер"},
        {L"settings.showaddress",   L"Показывать адресную строку"},
        {L"settings.showstatus",    L"Показывать строку состояния"},
        {L"settings.autohidetoolbar", L"Показывать панель просмотра только при наведении"},
        {L"settings.detachedtoolbar", L"Всегда показывать панель в открепленном окне"},
        {L"settings.hidefilelist", L"Скрыть только список файлов (расширить дерево)"},
        {L"settings.simplehidesidenav", L"В простом режиме при скрытой боковой панели скрывать и ряд маленьких кнопок"},
        {L"settings.simplehidesidenav.note", L"Наведите курсор на самый верх окна, чтобы показать ряд поверх изображения"},
        {L"settings.pagegauge",       L"Показывать шкалу страниц при наведении курсора на низ области просмотра"},
        {L"settings.pagegaugealways", L"Всегда показывать шкалу страниц (не закрывая изображение)"},
        {L"settings.hidecursor",      L"Скрывать курсор, если мышь не двигается над изображением"},
        {L"settings.aisection", L"ИИ"},
        {L"settings.aiupscale", L"Улучшать увеличенные изображения с помощью ИИ"},
        {L"settings.aiupscale.note", L"«waifu2x», ИИ для увеличения манги и иллюстраций, перерисовывает изображение в двойном размере с чёткими линиями и текстом и убирает шум JPEG. Работает на GPU этого ПК и никуда не отправляет изображения. Исходные файлы не меняются. Действует только на изображения, показанные крупнее оригинала"},
        {L"status.ainotavailable", L"Улучшение с помощью ИИ недоступно на этом ПК"},
        {L"settings.starrating", L"Использовать оценки звёздами (1–5)"},
        {L"settings.starrating.note", L"Если включено, щёлкайте звёзды на панели, чтобы ставить книгам и изображениям оценки от 1 до 5. Оценённое группируется на экране ★ по числу звёзд"},
        {L"settings.action",        L"Действие"},
        {L"settings.key",           L"Клавиша"},
        {L"settings.addkey",        L"Добавить ввод..."},
        {L"settings.removekey",     L"Удалить ввод"},
        {L"settings.resetkeys",     L"Сбросить клавиши"},
        {L"settings.resetall",      L"Сбросить всё"},
        {L"settings.ok",            L"OK"},
        {L"settings.cancel",        L"Отмена"},
        {L"settings.resetconfirm",  L"Сбросить все настройки?"},
        {L"settings.keycapture",    L"Ввод клавиши"},
        {L"settings.keyprompt",     L"Нажмите клавишу, кнопку мыши или прокрутите колесо.\n\nДвойной клик и Ctrl / Shift / Alt + левый/правый клик\nвыполняйте в этом окне."},
        {L"input.left", L"Левый клик"},
        {L"input.right", L"Правый клик"},
        {L"input.middle", L"Средняя кнопка"},
        {L"input.x1", L"Кнопка «Назад»"},
        {L"input.x2", L"Кнопка «Вперёд»"},
        {L"input.wheel_up", L"Колесо вверх"},
        {L"input.wheel_down", L"Колесо вниз"},
        {L"input.tilt_left", L"Наклон влево"},
        {L"input.tilt_right", L"Наклон вправо"},
        {L"input.mid_wheel_up", L"Средняя кнопка + колесо вверх"},
        {L"input.mid_wheel_down", L"Средняя кнопка + колесо вниз"},
        {L"input.dblclick", L"Двойной клик"},
        {L"input.gesture", L"Жест"},
        {L"gesture.none", L"(нет)"},
        {L"settings.keyprompt.gesture", L"Проведите с зажатой правой кнопкой, чтобы назначить жест мышью."},
        {L"kb.zoom_in_smooth", L"Плавно увеличить"},
        {L"kb.zoom_out_smooth", L"Плавно уменьшить"},
        {L"settings.keyconflict", L"Этот ввод уже назначен указанному действию. Переназначить?"},
        // Диалог справки
        {L"help.title",         L"Справка - Как пользоваться karikari"},
        {L"help.tab.basic",     L"Основы"},
        {L"help.tab.view",      L"Режим отображения"},
        {L"help.tab.tree",      L"Дерево"},
        {L"help.tab.file",      L"Работа с файлами"},
        {L"help.tab.settings",  L"Настройки"},
        {L"help.tab.about",     L"О программе"},
        {L"help.version",       L"Версия 1.0.0"},
        {L"help.subtitle",      L"Просмотрщик изображений, видео и архивов"},
        {L"help.authorlabel",   L"Автор:"},
        {L"help.authorname",    L"shimao"},
        {L"help.desclabel",     L"Описание:"},
        {L"help.desc1",         L"Просмотр архивов ZIP/RAR/7z напрямую. Поддержка разворота и воспроизведения видео."},
        {L"help.desc2",         L""},
        {L"help.close",         L"Закрыть"},
        {L"help.checkupdate",    L"Проверить обновления"},
        {L"help.update.checking", L"Проверка..."},
        {L"help.update.latest",  L"У вас последняя версия"},
        {L"help.update.available", L"Доступна v%s"},
        {L"update.popup", L"Доступна новая версия %s.\nОткрыть страницу загрузки?"},
        {L"help.update.error",   L"Не удалось проверить"},
        {L"help.update.download", L"Скачать"},
        {L"help.text.basic",
            L"■ Просмотр изображений\r\n"
            L"  ・Выберите папку или архив в дереве или списке файлов слева\r\n"
            L"  ・Используйте клавиши ← → или колесо мыши для перелистывания\r\n"
            L"  ・Нажмите Home / End для перехода к первой или последней странице\r\n"
            L"  ・«{settings.clickzones}» включено по умолчанию (переключается кнопкой с курсором на панели просмотра). Изображение разделено на 13 областей, у каждой своё действие\r\n"
            L"  ・Включите «{settings.zonemore}» на вкладке «{settings.tab.click}», чтобы разделить верхний и нижний ряды на 7, а левый и правый столбцы — на верх / середину / низ: всего 20 областей по краям (новые области сначала — «{settings.zone.none}»). Новые области, оставленные как «{settings.zone.none}», становятся частью соседней средней кнопки\r\n"
            L"  ・«Размер областей щелчка» на вкладке «{settings.tab.click}» сразу сужает области слева/справа и сверху/снизу (от 5 до 25 %; 19 — по умолчанию; рисунок рядом показывает размер)\r\n"
            L"  ・По умолчанию: слева/справа — листание (слева — следующая), верхний левый/правый угол — последняя/первая страница, центр сверху/снизу — предыдущий/следующий архив или папка, внутренние верхние области — «{kb.image_only}» и переход в родительскую папку, нижний ряд — книжная полка, история, список миниатюр и звёзды\r\n"
            L"  ・Если включить «{settings.reversepage}», лево и право меняются местами для страниц и для первой/последней страницы\r\n"
            L"  ・Действие каждой области, кроме центра, можно изменить на вкладке «{settings.tab.click}» в настройках (двойной щелчок в центре переключает полноэкранный режим)\r\n"
            L"  ・Клавиши в справке указаны по умолчанию. Их можно изменить на вкладке «{settings.tab.shortcuts}»\r\n"
            L"\r\n"
            L"■ Открытие архивов\r\n"
            L"  ・Поддерживаются архивы ZIP, 7z, RAR, TAR (включая tar.gz и подобные), CBZ, CBR, CB7, CBT и LZH\r\n"
            L"  ・PDF и EPUB с изображениями открываются как книга, так же как архивы\r\n"
            L"  ・При открытом архиве ↑ ↓ переходят к предыдущему или следующему архиву в той же папке\r\n"
            L"  ・При просмотре папки на полном экране ↑ ↓ переходят к предыдущей или следующей папке\r\n"
            L"\r\n"
            L"■ Воспроизведение видео и аудио\r\n"
            L"  ・Нажмите Пробел для переключения воспроизведения/паузы\r\n"
            L"  ・Нажмите кнопку «A» на панели воспроизведения для включения/выключения автовоспроизведения\r\n"
            L"  ・Кнопка повтора на панели воспроизведения переключает режимы: выключено, повтор этого файла, переход к следующему видео или аудио в той же папке или архиве. Если включено «{settings.wrap}», после последнего начнётся первый\r\n"
            L"\r\n"
            L"■ Миниатюры архива\r\n"
            L"  ・При открытии архива его изображения сначала показываются миниатюрами справа. Щёлкните, чтобы открыть страницу\r\n"
            L"  ・Во время просмотра страницы нажмите «{kb.nav_up}» (Alt+↑), чтобы вернуться к миниатюрам\r\n"
            L"  ・Вращайте колесо, удерживая его нажатым, или используйте Ctrl+колесо, чтобы изменить размер миниатюр\r\n"
            L"  ・Кнопка на панели инструментов просмотра переключает «{settings.archivelist}»\r\n"
            L"\r\n"
            L"■ Жесты мышью\r\n"
            L"  ・Над областью просмотра и списком миниатюр справа зажмите правую кнопку, проведите и отпустите\r\n"
            L"  ・← {kb.nav_back}　→ {kb.nav_forward}　↑ {kb.prev_archive}　↓ {kb.next_archive}　↑↓ {kb.nav_up}　↓← {kb.last_page}　↓→ {kb.first_page}\r\n"
            L"  ・Нажмите Esc или щёлкните левой кнопкой во время рисования, чтобы отменить\r\n"
            L"  ・На вкладке «{settings.tab.gesture}» в настройках можно изменить жесты или рисовать и левой кнопкой\r\n"},
        {L"help.text.view",
            L"■ Двухстраничный режим\r\n"
            L"  ・В автоматическом режиме портретные изображения показываются парой, альбомные — по одному\r\n"
            L"  ・Нажмите 1 для одиночного, 2 для двойного, 3 для автоматического режима\r\n"
            L"  ・{kb.binding} (B): {kb.bind_ltr} / {kb.bind_rtl}\r\n"
            L"\r\n"
            L"■ Масштабирование\r\n"
            L"  ・Удерживайте Ctrl и используйте колесо мыши для плавного масштабирования\r\n"
            L"  ・Плавно масштабировать можно и вращая колесо, удерживая его нажатым\r\n"
            L"  ・Ctrl+0 сбрасывает масштаб до 100%. Для реального размера используйте «{kb.original}»\r\n"
            L"  ・Кнопка с замком рядом с масштабом переключает «{settings.keepzoom}» (правый щелчок по масштабу делает то же)\r\n"
            L"\r\n"
            L"■ Поворот\r\n"
            L"  ・Поворачивайте изображения кнопкой панели инструментов или Ctrl+R\r\n"
            L"  ・Поворот сохраняется при смене страниц в пределах одной книги или папки (отключается параметром «{settings.keeprotation}» в настройках). При показе двух страниц поворот недоступен\r\n"
            L"\r\n"
            L"■ Полноэкранный режим\r\n"
            L"  ・Нажмите F11 для переключения полноэкранного режима\r\n"
            L"  ・Нажмите Esc для возврата к обычному виду\r\n"
            L"  ・{menu.simple_mode} (X): скрывает панели, остаётся только боковая\r\n"
            L"  ・Кнопка справа на панели навигации в виде окна с нижней областью скрывает только список файлов и растягивает дерево до низа. Нажмите ещё раз, чтобы вернуть список. Листать страницы можно как обычно\r\n"
            L"  ・Соседняя кнопка в виде окна с верхней областью скрывает только панель просмотра. Нажмите ещё раз, чтобы вернуть её\r\n"
            L"  ・Двойной щелчок тоже переключает полноэкранный режим (в областях с назначенным действием выполняется это действие; по умолчанию полноэкранный режим переключается только в центре)\r\n"
            L"\r\n"
            L"■ Панели\r\n"
            L"  ・В разделе «{settings.display}» настроек можно скрыть адресную строку и строку состояния\r\n"
            L"  ・Адресная строка (где можно ввести путь для перехода) сначала скрыта. Чтобы показать её, включите «{settings.showaddress}»\r\n"
            L"  ・Включите там «{settings.autohidetoolbar}», чтобы панель появлялась только при наведении курсора на самый верх правой области; изображение тогда занимает всю область\r\n"
            L"\r\n"
            L"■ Шкала страниц\r\n"
            L"  ・Подведите курсор к нижней части области просмотра, чтобы показать шкалу. Щёлкните или перетащите, чтобы перейти к странице; появятся миниатюра и номер страницы\r\n"
            L"  ・Отключается параметром «{settings.pagegauge}» на вкладке «{settings.display}» в настройках\r\n"
            L"  ・Включите «{settings.pagegaugealways}», чтобы под изображением всегда была узкая шкала с номером страницы. Изображение размещается над ней и не перекрывается. Для видео и при единственном изображении шкала не показывается\r\n"
            L"\r\n"
            L"■ Скрытие курсора\r\n"
            L"  ・Если не двигать мышь над изображением 3 секунды, курсор и подсказка области щелчка исчезают. При движении они появляются снова. Щелчки и колесо работают и при скрытом курсоре\r\n"
            L"  ・Отключается параметром «{settings.hidecursor}» на вкладке «{settings.display}» в настройках\r\n"
            L"\r\n"
            L"■ Сенсорное управление\r\n"
            L"  ・Сведение пальцев — масштаб, свайп вбок — предыдущая/следующая страница, при увеличении перетаскивание сдвигает изображение\r\n"
            L"\r\n"
            L"■ Автолистание\r\n"
            L"  ・Запуск и остановка — кнопкой воспроизведения на панели просмотра или клавишей A. Щелчок правой кнопкой по кнопке — выбор интервала (от 1 до 60 секунд)\r\n"
            L"  ・Включите «Случайный порядок» в меню, чтобы каждый раз показывать случайную страницу из текущей папки или архива (возможны повторы, показ не останавливается). При ручном перелистывании порядок обычный\r\n"
            L"  ・Если перелистнуть вручную, автолистание продолжается, а ожидание начинается заново. В конце книги действует «{settings.wrap}» (если выключено — остановка)\r\n"
            L"  ・На страницах с видео и аудио и пока показан список миниатюр оно ждёт\r\n"
            L"\r\n"
            L"■ {corr.title}\r\n"
            L"  ・Нажмите E или «{settings.correction.open}» в пункте «{corr.title}» на вкладке «{settings.display}» в настройках, чтобы открыть окно. При открытом окне можно листать страницы, изменения видны сразу. Исходные файлы не меняются\r\n"
            L"  ・Выберите ближайший «{corr.preset}» и подстройте ползунками. Правый щелчок по ползунку возвращает его начальное значение. «{corr.save}» сохраняет ваши настройки\r\n"
            L"  ・Shift+E включает и выключает коррекцию. С «{corr.own}» значения для этой книги запоминаются отдельно\r\n"
            L"  ・Кнопка на панели сначала скрыта (её можно показать при правке панели). На видео и миниатюры коррекция не действует\r\n"
            L"\r\n"
            L"■ {settings.aiupscale}\r\n"
            L"  ・Используется ИИ «waifu2x». Он обучен на множестве иллюстраций: перерисовывает изображение с удвоением ширины и высоты, делает размытые линии и текст чёткими и убирает шум JPEG. Предназначен для манги и иллюстраций; на фотографиях может пропасть мелкая фактура\r\n"
            L"  ・Действует только на изображения, показанные крупнее оригинала. Для маленьких изображений включите «{settings.enlarge}» или увеличьте масштаб. Изображения больше экрана показываются уменьшенными, поэтому не меняются\r\n"
            L"  ・Сначала появляется обычное изображение, затем оно заменяется готовым. Обработка идёт на GPU этого ПК, в интернет ничего не отправляется. Нужен GPU с поддержкой Vulkan. Исходные файлы не меняются\r\n"
            L"  ・Не действует на PDF, видео, анимированные изображения, изображения с прозрачностью и изображения больше примерно 4,2 мегапикселя. Назначьте клавишу на вкладке «{settings.tab.shortcuts}» в настройках, чтобы сравнивать\r\n"
            L"\r\n"
            L"■ Открепить / вернуть просмотр\r\n"
            L"  ・Кнопка справа на панели просмотра открепляет просмотр в отдельное окно. Закройте это окно, чтобы вернуть его. В этом окне панель появляется, только если навести курсор на верх. Чтобы панель была видна всегда, включите «{settings.detachedtoolbar}» на вкладке «{settings.display}» в настройках (кроме видео и полноэкранного режима)\r\n"},
        {L"help.text.tree",
            L"■ Четыре режима\r\n"
            L"  ・Обычный режим: Показывает избранное, часто используемые папки и диски\r\n"
            L"  ・Режим полки: Показывает только зарегистрированные архивы и папки\r\n"
            L"    Можно создавать полки для организации\r\n"
            L"  ・Режим истории: Список открытых архивов, видео и аудио, сначала новейшие\r\n"
            L"  ・Режим ★: показывает оценённое, сгруппированное по числу звёзд\r\n"
            L"  ・В простом режиме маленькие кнопки над деревом переключают режимы, открывают настройки и могут показать панель просмотрщика\r\n"
            L"  ・В простом режиме при скрытой боковой панели можно скрыть и ряд маленьких кнопок (настройки). Он появляется, если навести курсор на верх окна\r\n"
            L"  ・⤒ {ui.treetop}　○ {ui.treereveal}　⤓ {ui.treebottom}\r\n"
            L"\r\n"
            L"■ Избранное\r\n"
            L"  ・Щёлкните правой кнопкой по папке или архиву и выберите «{ctx.addfav}»\r\n"
            L"  ・Чтобы убрать: правый щелчок, «{ctx.removefav}» (сам файл не удаляется)\r\n"
            L"\r\n"
            L"■ Полка\r\n"
            L"  ・Правый щелчок, «{ctx.addshelf}», чтобы добавить на выбранную полку\r\n"
            L"  ・Правый щелчок по папке, «{ctx.shelfascat}», чтобы добавить\r\n"
            L"    сразу все вложенные папки, архивы и изображения\r\n"
            L"  ・Полка, созданная так, следует за папкой: если её содержимое изменится, полка обновится при следующем показе\r\n"
            L"\r\n"
            L"■ Оценки звёздами (1–5)\r\n"
            L"  ・Наведите курсор на пять звёзд на панели просмотра и щёлкните, чтобы оценить текущую книгу или изображение. Повторный щелчок по той же оценке убирает её (также Ctrl+1–5 или правый щелчок, «{ctx.rate}»)\r\n"
            L"  ・Кнопка ★ на панели навигации открывает экран ★: он устроен как книжная полка, с разделом для каждого числа звёзд. Щёлкните элемент, чтобы открыть его на его месте. Для архива или PDF оценка ставится всему архиву\r\n"
            L"  ・Отключается параметром «{settings.starrating}» на вкладке «{settings.display}» в настройках. Оценки сохраняются\r\n"
            L"\r\n"
            L"■ NAS и другие компьютеры (сеть)\r\n"
            L"  ・Раскройте «{tree.network}» под дисками в дереве, чтобы увидеть NAS и компьютеры в вашей сети (поиск всех устройств может занять около 30 секунд)\r\n"
            L"  ・Если нужного нет, нажмите «{net.add}» и введите имя или IP-адрес. Чтобы убрать, щёлкните правой кнопкой и выберите «{net.remove}»\r\n"
            L"  ・Если нужен пароль, его запросит Windows. В настройках karikari он не сохраняется\r\n"
            L"  ・Если появилось «{net.offline}», сверните и снова раскройте пункт, чтобы повторить попытку\r\n"
            L"\r\n"
            L"■ Фильтр дерева\r\n"
            L"  ・Введите текст в поле в строке заголовка — останутся только элементы, в имени которых он есть\r\n"
            L"  ・Обычный режим: Ищет в открытых папках (не в закрытых)\r\n"
            L"  ・Режим полки: Ищет на всех полках и в книгах на них\r\n"
            L"  ・Совпадения выделяются жирным. Очистите поле, чтобы вернуться\r\n"
            L"  ・При смене режима поле очищается\r\n"},
        {L"help.text.file",
            L"■ Список файлов\r\n"
            L"  ・Используйте верхние кнопки для переключения между списком и сеткой (миниатюры)\r\n"
            L"  ・В режиме сетки размер миниатюр меняется с помощью Ctrl+колесо или вращением нажатого колеса\r\n"
            L"  ・{nav.hover} (P): появляется при наведении на изображение или архив\r\n"
            L"\r\n"
            L"■ Переименование\r\n"
            L"  ・Выберите файл или папку и нажмите F2 для редактирования имени\r\n"
            L"\r\n"
            L"■ Удаление файлов\r\n"
            L"  ・Нажмите Delete или используйте контекстное меню для удаления\r\n"
            L"  ・Удалённые файлы попадают в Корзину. Там, где её нет (например, в сети),\r\n"
            L"    перед окончательным удалением запрашивается подтверждение\r\n"
            L"\r\n"
            L"■ Фильтрация файлов\r\n"
            L"  ・Введите текст в поле над списком файлов,\r\n"
            L"    чтобы показать только совпадающие файлы\r\n"
            L"\r\n"
            L"■ Поиск во вложенных папках (глубокий фильтр)\r\n"
            L"  ・Кнопка с лупой справа от поля фильтра дерева (Ctrl+Shift+F) заставляет поле искать вглубь. Повторное нажатие возвращает как было\r\n"
            L"  ・Введите часть имени и нажмите Enter: обходятся все папки ниже выбранной в дереве (внутри архивов не ищет)\r\n"
            L"  ・Дерево показывает только путь до этой папки и подходящие папки, архивы, изображения и видео, жирным\r\n"
            L"  ・Щелчок по строке открывает её, как в обычном дереве (изображение открывает свою папку и показывается)\r\n"
            L"  ・Щёлкните папку правой кнопкой и выберите «Искать в этой папке…», чтобы искать оттуда\r\n"
            L"  ・Слова через пробел должны все быть в имени. Esc останавливает; пустое поле возвращает дерево\r\n"},
        {L"help.text.settings",
            L"  ・Язык и тема ({settings.theme.light} / {settings.theme.dark}) меняются сразу при выборе\r\n"
            L"    и сохраняются кнопкой «{settings.ok}»\r\n"
            L"  ・Остальные настройки применяются кнопкой «{settings.ok}»\r\n"
            L"\r\n"
            L"■ Изменение сочетаний клавиш\r\n"
            L"  ・Настройте все клавиши на вкладке «{settings.tab.shortcuts}» в настройках\r\n"
            L"  ・Можно назначить несколько клавиш одному действию\r\n"
            L"  ・Можно назначить кнопки мыши, колесо, F13-F24 и мультимедийные клавиши\r\n"
            L"\r\n"
            L"■ Изменение жестов мышью\r\n"
            L"  ・На вкладке «{settings.tab.gesture}» можно добавлять, изменять и удалять жесты. Нарисуйте жест или используйте кнопки со стрелками\r\n"
            L"  ・Также можно выбрать кнопку (правая или левая), показ следа и его цвет\r\n"
            L"  ・Контекстное меню справа (просмотр и список) по умолчанию выключено. Его можно включить на этой вкладке\r\n"
            L"\r\n"
            L"■ Выбор и порядок кнопок панелей\r\n"
            L"  ・На вкладке «{settings.display}» в пункте «{settings.toolbarbuttons}» нажмите «{toolbar.edit}». Настройки сохранятся и закроются, и начнётся правка\r\n"
            L"  ・Перетаскивайте кнопки, чтобы переместить их. Щёлкните панель правой кнопкой, чтобы показать или скрыть кнопки (там же «{toolbar.reset}»)\r\n"
            L"  ・Когда закончите, нажмите «{toolbar.done}» или клавишу Esc\r\n"},
    };
}

static void LoadVi()
{
    g_strings = {
        {L"tree.desktop",    L"Màn hình nền"},
        {L"tree.downloads",  L"Tải xuống"},
        {L"tree.documents",  L"Tài liệu"},
        {L"tree.pictures",   L"Hình ảnh"},
        {L"tree.videos",     L"Video"},
        {L"tree.music",      L"Nhạc"},
        {L"tree.localdisk",  L"Ổ đĩa cục bộ"},
        {L"tree.network", L"Mạng"},
        {L"net.searching", L"Đang tìm…"},
        {L"net.none", L"Không tìm thấy"},
        {L"net.add", L"Thêm NAS hoặc thư mục chia sẻ…"},
        {L"net.rescan", L"Tìm lại"},
        {L"net.remove", L"Xóa khỏi danh sách"},
        {L"net.addtitle", L"Thêm NAS hoặc thư mục chia sẻ"},
        {L"net.prompt", L"Tên hoặc địa chỉ IP của NAS (vd: 192.168.1.10)"},
        {L"net.badname", L"Không thể dùng tên này"},
        {L"net.offline", L"Không thể kết nối"},
        {L"net.denied", L"Không thể truy cập"},
        {L"list.name",       L"Tên"},
        {L"list.size",       L"Kích thước"},
        {L"list.type",       L"Loại"},
        {L"list.date",       L"Ngày sửa đổi"},
        {L"list.filter",     L"Bộ lọc"},
        {L"type.folder",     L"Thư mục"},
        {L"type.file",       L"Tệp"},
        {L"type.jpeg",       L"Ảnh JPEG"},
        {L"type.png",        L"Ảnh PNG"},
        {L"type.svg",        L"Ảnh SVG"},
        {L"type.psd",        L"Ảnh PSD"},
        {L"type.gif",        L"Ảnh GIF"},
        {L"type.bmp",        L"Ảnh BMP"},
        {L"type.webp",       L"Ảnh WebP"},
        {L"type.avif",       L"Ảnh AVIF"},
        {L"type.tiff",       L"Ảnh TIFF"},
        {L"type.ico",        L"Biểu tượng"},
        {L"type.zip",        L"Tệp nén ZIP"},
        {L"type.7z",         L"Tệp nén 7z"},
        {L"type.rar",        L"Tệp nén RAR"},
        {L"type.lzh",        L"Tệp nén LZH"},
        {L"type.pdf",        L"Tài liệu PDF"},
        {L"type.epub",       L"Sách điện tử EPUB"},
        {L"ctx.fullscreen",      L"Toàn màn hình"},
        {L"ctx.copyimage",       L"Sao chép ảnh"},
        {L"ctx.copypath",        L"Sao chép đường dẫn"},
        {L"ctx.copyparentpath",  L"Sao chép đường dẫn thư mục cha"},
        {L"ctx.openassoc",       L"Mở bằng ứng dụng mặc định"},
        {L"ctx.explorer",        L"Hiển thị trong Explorer"},
        {L"ctx.addfav",          L"Thêm vào yêu thích"},
        {L"ctx.removefav",       L"Xóa khỏi yêu thích"},
        {L"ctx.removehistory",   L"Xóa khỏi lịch sử"},
        {L"ui.stars",          L"Gắn sao"},
        {L"settings.toolbarbuttons", L"Thay đổi các nút ở phía trên màn hình"},
        {L"toolbar.edit", L"Thay đổi..."},
        {L"corr.title", L"Chỉnh ảnh"},
        {L"corr.on", L"Áp dụng chỉnh ảnh"},
        {L"corr.own", L"Dùng thiết lập riêng cho sách này"},
        {L"corr.preset", L"Mẫu có sẵn"},
        {L"corr.preset.custom", L"(Tự chỉnh)"},
        {L"corr.preset.none", L"Không chỉnh"},
        {L"corr.preset.line", L"Làm rõ nét mờ"},
        {L"corr.preset.yellow", L"Sách ố vàng"},
        {L"corr.preset.dark", L"Bản quét tối"},
        {L"corr.preset.night", L"Đọc ban đêm"},
        {L"corr.save", L"Lưu..."},
        {L"corr.savename", L"Tên mẫu"},
        {L"corr.delete", L"Xóa"},
        {L"corr.tab.basic", L"Cơ bản"},
        {L"corr.tab.color", L"Màu sắc"},
        {L"corr.tab.tone", L"Sáng tối"},
        {L"corr.tab.edge", L"Đường nét"},
        {L"corr.auto", L"Tự động"},
        {L"corr.brightness", L"Độ sáng"},
        {L"corr.contrast", L"Tương phản"},
        {L"corr.sharpen", L"Độ sắc nét"},
        {L"corr.gray", L"Đen trắng"},
        {L"corr.tone", L"Màu"},
        {L"corr.tone.color", L"Giữ nguyên"},
        {L"corr.tone.gray", L"Đen trắng"},
        {L"corr.tone.sepia", L"Nâu cổ điển"},
        {L"corr.paper", L"Khử ố vàng"},
        {L"corr.temperature", L"Nhiệt độ màu"},
        {L"corr.saturation", L"Độ bão hòa"},
        {L"corr.invert", L"Đảo ngược sáng tối"},
        {L"corr.gamma", L"Gamma"},
        {L"corr.inblack", L"Điểm đen vào"},
        {L"corr.inwhite", L"Điểm trắng vào"},
        {L"corr.outblack", L"Điểm đen ra"},
        {L"corr.outwhite", L"Điểm trắng ra"},
        {L"corr.curve", L"Đường cong tông"},
        {L"corr.ch.all", L"Tất cả"},
        {L"corr.ch.red", L"Đỏ"},
        {L"corr.ch.green", L"Lục"},
        {L"corr.ch.blue", L"Lam"},
        {L"corr.curvereset", L"Đặt lại đường cong"},
        {L"corr.curvenote", L"Nhấp vào đường để thêm điểm, kéo để di chuyển. Nhấp chuột phải vào điểm để xóa. Hình màu xám là phân bố độ sáng của trang hiện tại"},
        {L"corr.radius", L"Bán kính"},
        {L"corr.threshold", L"Ngưỡng"},
        {L"corr.blur", L"Làm mờ"},
        {L"corr.compare", L"Giữ để xem ảnh gốc"},
        {L"corr.reset", L"Đặt lại"},
        {L"corr.close", L"Đóng"},
        {L"settings.correction.open", L"Mở..."},
        {L"kb.correction", L"Cửa sổ chỉnh ảnh"},
        {L"kb.correction_toggle", L"Bật/tắt chỉnh ảnh"},
        {L"settings.toolbarbuttons.note", L"Ẩn các nút không dùng hoặc đổi thứ tự. Cửa sổ này sẽ đóng (các thay đổi được lưu) và hướng dẫn hiện trên màn hình"},
        {L"settings.correction.note", L"Giúp nét mờ, trang ố vàng và bản quét tối dễ xem hơn. Tệp gốc không bị thay đổi"},
        {L"toolbar.help.title", L"Đang chỉnh sửa nút thanh công cụ"},
        {L"toolbar.help", L"• Di chuyển: kéo nút bằng chuột trái (sang bên nào cũng được)\n• Ẩn / hiện: nhấp chuột phải vào thanh công cụ và đổi dấu chọn\n• Đưa về ban đầu: \"Khôi phục nút mặc định\" trong menu chuột phải\n\nKhi xong, nhấn nút bên dưới hoặc phím Esc"},
        {L"toolbar.done", L"Kết thúc chỉnh sửa"},
        {L"toolbar.zoomnumber", L"Phần trăm thu phóng"},
        {L"toolbar.pagenumber", L"Số trang"},
        {L"toolbar.reset", L"Khôi phục nút mặc định"},
        {L"toolbar.arrangetip", L"Kéo để sắp xếp lại, nhấp chuột phải để hiện hoặc ẩn (Esc để kết thúc)"},
        {L"viewer.detach",     L"Tách trình xem ra cửa sổ riêng"},
        {L"viewer.attach",     L"Đưa trình xem về cửa sổ chính"},
        {L"ctx.removestar",    L"Bỏ sao"},
        {L"stars.unrated", L"Chưa xếp hạng"},
        {L"ctx.rate", L"Xếp hạng"},
        {L"ctx.rateclear", L"Xóa xếp hạng"},
        {L"status.ratingRemoved", L"Đã xóa xếp hạng"},
        {L"stars.empty",       L"Chưa có mục nào (xếp hạng bằng các ngôi sao phía trên trình xem)"},
        {L"history.empty",     L"Chưa có lịch sử"},
        {L"dlg.starsclear",    L"Bỏ tất cả sao?"},
        {L"ctx.removemissingstars", L"Bỏ sao không tìm thấy (%d)"},
        {L"dlg.removemissingstars", L"Bỏ %d sao có tệp không tìm thấy?"},
        {L"shelf.empty",         L"Kệ sách này chưa có sách nào"},
        {L"shelf.books",         L"%d cuốn"},
        {L"folder.empty",        L"Thư mục này trống"},
        {L"shelf.none",          L"Chưa có kệ sách nào"},
        {L"ctx.rename",          L"Đổi tên"},
        {L"ctx.delete",          L"Xóa"},
        {L"ctx.properties",      L"Thuộc tính"},
        {L"open.media", L"Ảnh, tệp nén, video và âm thanh"},
        {L"open.all", L"Tất cả tệp"},
        {L"dlg.confirm",    L"Xác nhận"},
        {L"dlg.delete",     L"Xóa \"%s\"?"},
        {L"dlg.settings",   L"Cài đặt"},
        {L"status.cantplay",     L"Không thể phát (hãy đặt libmpv-2.dll)"},
        {L"status.cantopen",     L"Không thể mở tệp nén (không tìm thấy 7z.dll)"},
        {L"notice.extract",      L"Vui lòng giải nén toàn bộ tệp zip trước khi chạy.\n\nNếu chạy trực tiếp từ trong zip, các tệp cần thiết không tải được, không thể mở tệp nén và video, và cài đặt không được giữ lại."},
        {L"notice.missing",      L"Không thể tải tệp cần thiết nên không thể mở tệp nén.\nHãy đặt tệp vào cùng thư mục với karikari.exe."},
        {L"status.loading",      L"Đang tải..."},
        {L"status.loadfailed", L"Không thể tải ảnh (hỏng hoặc không hỗ trợ)"},
        {L"status.encrypted", L"Không hỗ trợ tệp nén có mật khẩu"},
        {L"status.nofiles", L"Không có tệp nào để hiển thị"},
        {L"status.notfound", L"Không tìm thấy tệp"},
        {L"viewer.zone.prevpage", L"Trang trước"},
        {L"viewer.zone.nextpage", L"Trang sau"},
        {L"viewer.zone.prevbook", L"Tệp nén trước"},
        {L"viewer.zone.nextbook", L"Tệp nén sau"},
        {L"viewer.zone.prevfolder", L"Thư mục trước"},
        {L"viewer.zone.nextfolder", L"Thư mục sau"},
        {L"status.nospace", L"Không đủ dung lượng đĩa để mở tệp nén bên trong"},
        {L"nav.history",    L"Lịch sử"},
        {L"nav.favorites",  L"Yêu thích"},
        {L"ui.folder",      L"Thư mục"},
        {L"ui.treetop",     L"Lên đầu"},
        {L"ui.treebottom",  L"Xuống cuối"},
        {L"ui.treereveal",  L"Hiện vị trí hiện tại"},
        {L"ui.address",     L" Địa chỉ(A)"},
        {L"ui.bookshelf",   L"Tủ sách"},
        {L"ui.history",     L"Lịch sử"},
        {L"ui.settings",    L"Cài đặt"},
        {L"ui.help",        L"Trợ giúp"},
        {L"nav.back",       L"Quay lại"},
        {L"nav.forward",    L"Tiến"},
        {L"nav.up",         L"Lên"},
        {L"nav.simple_viewertb", L"Hiện thanh công cụ trình xem (chế độ đơn giản)"},
        {L"nav.refresh",    L"Làm mới"},
        {L"nav.list",       L"Danh sách"},
        {L"nav.grid",       L"Lưới"},
        {L"nav.hover",      L"Xem trước"},
        {L"nav.toggle_bars", L"Ẩn các thanh"},
        {L"nav.toggle_sidebar", L"Ẩn thanh bên"},
        {L"nav.toggle_viewertb", L"Ẩn thanh công cụ trình xem"},
        {L"nav.toggle_navbar", L"Ẩn thanh điều hướng"},
        {L"nav.toggle_addressbar", L"Bật/tắt thanh địa chỉ"},
        {L"menu.open",        L"Mở..."},
        {L"menu.open_folder", L"Mở thư mục..."},
        {L"menu.simple_mode", L"Chế độ đơn giản"},
        {L"kb.fit_window",  L"Vừa cửa sổ"},
        {L"kb.fit_width",   L"Vừa chiều rộng"},
        {L"kb.fit_height",  L"Vừa chiều cao"},
        {L"kb.original",    L"Kích thước gốc"},
        {L"kb.zoom_in",     L"Phóng to"},
        {L"kb.zoom_out",    L"Thu nhỏ"},
        {L"kb.view_auto",   L"Tự động"},
        {L"kb.view_single", L"Trang đơn"},
        {L"kb.view_spread", L"Trang đôi"},
        {L"kb.binding",     L"Hướng đóng gáy"},
        {L"kb.rotate",      L"Xoay phải"},
        {L"kb.prev_page",      L"Trang trước"},
        {L"kb.next_page",      L"Trang kế"},
        {L"kb.first_page",     L"Trang đầu"},
        {L"kb.last_page",      L"Trang cuối"},
        {L"kb.prev_archive",   L"Kho trước"},
        {L"kb.next_archive",   L"Kho kế"},
        {L"kb.nav_back",       L"Quay lại"},
        {L"kb.nav_forward",    L"Tiến"},
        {L"kb.nav_up",         L"Thư mục cha"},
        {L"kb.open_item",      L"Mở/Mở rộng"},
        {L"kb.fullscreen",     L"Toàn màn hình"},
        {L"kb.zoom_reset",     L"Đặt lại thu phóng"},
        {L"kb.copy_image",     L"Sao chép ảnh"},
        {L"kb.rotate_ccw",     L"Xoay trái"},
        {L"kb.rename",         L"Đổi tên"},
        {L"kb.delete_file",    L"Xoá tệp"},
        {L"kb.play_pause",     L"Phát/Tạm dừng"},
        {L"kb.refresh",        L"Làm mới"},
        {L"kb.help",           L"Trợ giúp"},
        {L"kb.escape",         L"Thoát toàn màn hình"},
        {L"kb.bookshelf",      L"Chuyển đổi giá sách"},
        {L"kb.history",        L"Chuyển đổi lịch sử"},
        {L"kb.stars",         L"Bật/tắt mục gắn sao"},
        {L"kb.keep_zoom",     L"Giữ mức thu phóng"},
        {L"kb.simple_viewer_toolbar", L"Hiện thanh công cụ trình xem (chế độ đơn giản)"},
        {L"kb.list_view",      L"Dạng danh sách"},
        {L"kb.grid_view",      L"Dạng lưới"},
        {L"kb.hover_preview",  L"Xem trước khi rê chuột"},
        {L"kb.settings",       L"Cài đặt"},
        {L"kb.view_cycle",     L"Chuyển chế độ xem"},
        {L"kb.image_only",    L"Chỉ ảnh (chế độ đơn giản + ẩn thanh bên)"},
        {L"kb.page_list",     L"Danh sách hình thu nhỏ"},
        {L"kb.search",     L"Lọc sâu"},
        {L"ui.search",     L"Lọc sâu (tìm trong thư mục con)"},
        {L"search.cue",     L"Tìm sâu trong “%s”…"},
        {L"search.running",     L"Đang tìm…"},
        {L"search.count",     L"%d kết quả"},
        {L"search.limit",     L"%d kết quả (giới hạn)"},
        {L"ctx.searchhere",     L"Tìm trong thư mục này…"},
        {L"kb.slideshow",     L"Tự lật trang"},
        {L"kb.detach_viewer",  L"Tách / gắn lại trình xem"},
        {L"kb.rate_1", L"Xếp hạng 1 sao"},
        {L"kb.rate_2", L"Xếp hạng 2 sao"},
        {L"kb.rate_3", L"Xếp hạng 3 sao"},
        {L"kb.rate_4", L"Xếp hạng 4 sao"},
        {L"kb.rate_5", L"Xếp hạng 5 sao"},
        {L"kb.slideshow_shuffle",     L"Lật trang tự động ngẫu nhiên"},
        {L"slideshow.shuffle",     L"Ngẫu nhiên"},
        {L"slideshow.interval",     L"Khoảng thời gian tự lật trang"},
        {L"slideshow.seconds",     L"%d giây"},
        {L"slideshow.second1",     L"%d giây"},
        {L"slideshow.tip",     L"Nhấp chuột phải để chọn khoảng thời gian"},
        {L"kb.bind_ltr",       L"Đóng gáy trái"},
        {L"kb.bind_rtl",       L"Đóng gáy phải"},
        {L"ctx.addshelf",       L"Thêm vào tủ sách"},
        {L"ctx.removeshelf",    L"Xóa khỏi tủ sách"},
        {L"ctx.newshelf",       L"Tạo tủ sách mới..."},
        {L"ctx.shelfascat",     L"Thêm thư mục làm tủ sách"},
        {L"ctx.shelfname",      L"Tạo tủ sách mới"},
        {L"ctx.shelfprompt",    L"Nhập tên tủ sách:"},
        {L"ctx.deleteshelf",    L"Xóa tủ sách này"},
        {L"sort.asc",           L"Tăng dần"},
        {L"sort.desc",          L"Giảm dần"},
        {L"ui.clearall",        L"Xóa tất cả"},
        {L"ui.renamethis",      L"Đổi tên"},
        {L"ui.filter",          L"Bộ lọc..."},
        {L"edit.undo", L"Hoàn tác"},
        {L"edit.cut", L"Cắt"},
        {L"edit.copy", L"Sao chép"},
        {L"edit.paste", L"Dán"},
        {L"edit.delete", L"Xóa"},
        {L"edit.selectall", L"Chọn tất cả"},
        {L"drive.network",      L"Ổ đĩa mạng"},
        {L"drive.removable",    L"Đĩa di động"},
        {L"drive.cdrom",        L"Ổ đĩa CD/DVD"},
        {L"drive.local",        L"Ổ đĩa cục bộ"},
        {L"media.repeat.off",   L"Lặp lại: tắt"},
        {L"media.repeat.one",   L"Lặp lại: tệp này"},
        {L"media.repeat.next",  L"Lặp lại: phát tiếp video hoặc âm thanh kế tiếp"},
        {L"media.autoplay",     L"Tự động phát"},
        {L"media.speed",        L"Tốc độ phát"},
        {L"media.volume",       L"Âm lượng"},
        {L"dlg.bookshelfclear", L"Xóa tất cả mục trong tủ sách?"},
        {L"dlg.shelfdelete", L"Xóa kệ sách này? (Các tệp không bị xóa.)"},
        {L"dlg.historyclear",   L"Xóa toàn bộ lịch sử?"},
        {L"group.today",        L"Hôm nay"},
        {L"group.yesterday",    L"Hôm qua"},
        {L"group.thisweek",     L"Tuần này"},
        {L"group.lastweek",     L"Tuần trước"},
        {L"group.older",        L"Trước đó"},
        // Hộp thoại cài đặt
        {L"settings.tab.general",   L"Chung"},
        {L"settings.tab.shortcuts", L"Phím tắt"},
        {L"settings.nav",           L"Điều hướng"},
        {L"settings.wrap",          L"Lặp ở cuối"},
        {L"settings.spreadfirst",   L"Trang đầu đơn trong chế độ đôi"},
        {L"settings.spreadfirst.note", L"Khi xem hai trang, chỉ trang 1 (bìa) được hiển thị riêng một mình"},
        {L"settings.reversepage",   L"Bên phải là trang sau (nút chuyển trang và nhấp trái/phải trên màn hình)"},
        {L"settings.clickzones",    L"Thao tác bằng cách nhấp vào ảnh"},
        {L"settings.zonemore", L"Thêm vùng (20 vùng quanh mép)"},
        {L"settings.gesture",      L"Dùng cử chỉ chuột"},
        {L"settings.gesturetrail", L"Hiện vệt cử chỉ"},
        {L"settings.gesturecolor", L"Màu vệt"},
        {L"settings.gesturecolor.orange", L"Cam"},
        {L"settings.gesturecolor.green", L"Xanh lá"},
        {L"settings.gesturecolor.cyan", L"Xanh lơ"},
        {L"settings.gesturecolor.red", L"Đỏ"},
        {L"settings.gesturecolor.yellow", L"Vàng"},
        {L"settings.gesturecolor.system", L"Màu nhấn của Windows"},
        {L"settings.viewermenu", L"Hiện menu chuột phải ở khung phải (trình xem và danh sách)"},
        {L"settings.gesturebutton", L"Nút cử chỉ"},
        {L"settings.gesturebutton.right", L"Nút phải"},
        {L"settings.gesturebutton.left", L"Nút trái (chỉ trình xem)"},
        {L"settings.gesturebutton.both", L"Phải và trái (trái chỉ trong trình xem)"},
        {L"settings.tab.gesture", L"Cử chỉ chuột"},
        {L"settings.tab.click", L"Nhấp màn hình"},
        {L"settings.zone.none", L"Không"},
        {L"settings.zone.help", L"Ảnh được chia thành nhiều vùng; chọn thao tác nhấp chuột trái cho từng vùng ngoài vùng giữa. Ở vùng giữa, nhấp đúp để chuyển toàn màn hình, kéo để di chuyển ảnh."},
        {L"settings.zone.edge", L"Độ lớn vùng nhấp (%). Giá trị nhỏ hơn làm vùng trái/phải và trên/dưới hẹp lại, phần giữa (không làm gì) rộng ra"},
        {L"settings.zone.prevbook", L"Tệp nén / thư mục trước"},
        {L"settings.zone.nextbook", L"Tệp nén / thư mục sau"},
        {L"settings.gesture.add", L"Thêm"},
        {L"settings.gesture.edit", L"Sửa"},
        {L"settings.gesture.remove", L"Xóa"},
        {L"settings.gesture.reset", L"Đặt lại cử chỉ"},
        {L"settings.gesture.draw", L"Vẽ ở đây bằng cách kéo chuột"},
        {L"settings.gesture.clear", L"Xóa hết"},
        {L"settings.gesture.title", L"Sửa cử chỉ"},
        {L"settings.gesture.limit", L"Tối đa 4 nét. Không thể vẽ cùng một hướng hai lần liên tiếp"},
        {L"settings.fileload",      L"Tải tệp"},
        {L"settings.recursive",     L"Hiển thị ảnh thư mục con"},
        {L"settings.recursive.note", L"Khi mở thư mục, ảnh trong các thư mục con cũng được liệt kê cùng"},
        {L"settings.media",         L"Phương tiện"},
        {L"settings.autoplay",      L"Tự động phát"},
        {L"settings.perf",          L"Hiệu suất"},
        {L"settings.memsection",    L"Bộ nhớ"},
        {L"settings.cache",         L"Giới hạn bộ nhớ đệm"},
        {L"settings.cache.note", L"Giới hạn bộ nhớ để giữ ảnh đã tải trước. Càng lớn, quay lại trang trước càng nhanh"},
        {L"settings.thumbdisksection", L"Lưu ảnh thu nhỏ"},
        {L"settings.thumbdisk",     L"Lưu bìa tệp nén và thư mục vào ổ đĩa (lần sau hiển thị nhanh hơn)"},
        {L"settings.thumbdiskmb",   L"Giới hạn (MB)"},
        {L"settings.thumbdiskused", L"Đã dùng: %s"},
        {L"settings.thumbdiskclear",L"Xóa ảnh thu nhỏ đã lưu"},
        {L"settings.thumbdisknote",  L"Khi vượt giới hạn, những mục lâu không dùng nhất sẽ tự động bị xóa."},
        {L"settings.thumbdiskclearconfirm", L"Xóa tất cả ảnh thu nhỏ đã lưu (%s)?\n\nẢnh gốc và tệp nén gốc không bị xóa.\nẢnh thu nhỏ sẽ được tạo lại vào lần hiển thị sau (khi đó sẽ lâu hơn một chút)."},
        {L"settings.display",       L"Hiển thị"},
        {L"settings.uisection", L"Giao diện"},
        {L"settings.enlarge",       L"Phóng to ảnh nhỏ khi vừa cửa sổ"},
        {L"settings.archivelist",   L"Hiện ảnh thu nhỏ khi mở tệp nén"},
        {L"settings.keepzoom",      L"Giữ mức thu phóng khi chuyển trang (trang sau hiện từ chỗ bắt đầu đọc)"},
        {L"settings.keeprotation",  L"Giữ góc xoay ảnh trong cùng một sách hoặc thư mục"},
        {L"settings.theme", L"Giao diện"},
        {L"settings.theme.light", L"Sáng"},
        {L"settings.theme.dark", L"Tối"},
        {L"settings.checkupdate", L"Kiểm tra cập nhật khi khởi động"},
        {L"settings.language", L"Ngôn ngữ"},
        {L"settings.updates", L"Cập nhật"},
        {L"notice.openfail", L"Không thể mở trình duyệt. Hãy mở trang này:"},
        {L"notice.copyurl", L"Sao chép URL"},
        {L"settings.threshold",     L"Ảnh dọc đến (rộng/cao)"},
        {L"settings.threshold.note", L"Ở chế độ Tự động, trang có rộng ÷ cao không lớn hơn giá trị này được coi là trang dọc và hiển thị hai trang cạnh nhau"},
        {L"settings.thumbsize",     L"Kích thước ảnh nhỏ"},
        {L"settings.thumbsize.note", L"Kích thước ảnh ở chế độ lưới (danh sách ảnh thu nhỏ)"},
        {L"settings.previewsize",   L"Kích thước xem trước"},
        {L"settings.previewsize.note", L"Khi bật xem trước ở thanh điều hướng, đây là kích thước khung xem trước khi để con trỏ trên ảnh hoặc tệp nén trong cây hay danh sách"},
        {L"settings.fontsize",      L"Cỡ chữ"},
        {L"settings.fontsize.note", L"Cỡ chữ ở bên trái và bên dưới: cây, danh sách tệp, lịch sử, thanh trạng thái…"},
        {L"settings.navbarscale",      L"Cỡ nút thanh điều hướng (%)"},
        {L"settings.navbarscale.note", L"Cỡ các nút ở hàng trên cùng (lùi, tiến, giá sách, cài đặt…). Từ 50 đến 100; 100 là cỡ gốc"},
        {L"settings.showaddress",   L"Hiện thanh địa chỉ"},
        {L"settings.showstatus",    L"Hiện thanh trạng thái"},
        {L"settings.autohidetoolbar", L"Chỉ hiện thanh công cụ trình xem khi đưa con trỏ tới"},
        {L"settings.detachedtoolbar", L"Luôn hiện thanh công cụ trong cửa sổ đã tách"},
        {L"settings.hidefilelist", L"Chỉ ẩn danh sách tệp (mở rộng cây)"},
        {L"settings.simplehidesidenav", L"Ở chế độ đơn giản, khi ẩn thanh bên thì ẩn luôn hàng nút nhỏ phía trên"},
        {L"settings.simplehidesidenav.note", L"Đưa con trỏ lên mép trên cùng của cửa sổ để hiện hàng nút trên ảnh"},
        {L"settings.pagegauge",       L"Hiện thanh trang khi đưa con trỏ xuống dưới trình xem"},
        {L"settings.pagegaugealways", L"Luôn hiện thanh trang (không che ảnh)"},
        {L"settings.hidecursor",      L"Ẩn con trỏ khi không di chuyển chuột trên ảnh"},
        {L"settings.aisection", L"AI"},
        {L"settings.aiupscale", L"Nâng chất lượng ảnh phóng to bằng AI"},
        {L"settings.aiupscale.note", L"“waifu2x”, AI phóng to ảnh dành cho manga và tranh minh họa, vẽ lại ảnh lớn gấp đôi với nét và chữ rõ ràng, đồng thời khử nhiễu JPEG. AI chạy trên GPU của PC này và không gửi ảnh ra ngoài. Tệp gốc không thay đổi. Chỉ có tác dụng với ảnh hiển thị lớn hơn kích thước gốc"},
        {L"status.ainotavailable", L"Không thể dùng nâng cao bằng AI trên PC này"},
        {L"settings.starrating", L"Dùng xếp hạng sao (1–5)"},
        {L"settings.starrating.note", L"Khi bật, nhấp vào các ngôi sao trên thanh công cụ để xếp hạng sách và ảnh từ 1 đến 5. Các mục đã xếp hạng được nhóm theo số sao trong màn hình ★"},
        {L"settings.action",        L"Hành động"},
        {L"settings.key",           L"Phím"},
        {L"settings.addkey",        L"Thêm phím/nút..."},
        {L"settings.removekey",     L"Xóa phím/nút"},
        {L"settings.resetkeys",     L"Đặt lại phím tắt"},
        {L"settings.resetall",      L"Đặt lại tất cả"},
        {L"settings.ok",            L"OK"},
        {L"settings.cancel",        L"Hủy"},
        {L"settings.resetconfirm",  L"Đặt lại tất cả?"},
        {L"settings.keycapture",    L"Nhập phím"},
        {L"settings.keyprompt",     L"Nhấn phím, nút chuột hoặc lăn con lăn.\n\nNhấp đúp và Ctrl / Shift / Alt + nhấp trái/phải\nphải thực hiện trong cửa sổ này."},
        {L"input.left", L"Nhấp trái"},
        {L"input.right", L"Nhấp phải"},
        {L"input.middle", L"Nút giữa"},
        {L"input.x1", L"Nút lùi"},
        {L"input.x2", L"Nút tiến"},
        {L"input.wheel_up", L"Lăn lên"},
        {L"input.wheel_down", L"Lăn xuống"},
        {L"input.tilt_left", L"Nghiêng trái"},
        {L"input.tilt_right", L"Nghiêng phải"},
        {L"input.mid_wheel_up", L"Nút giữa + cuộn lên"},
        {L"input.mid_wheel_down", L"Nút giữa + cuộn xuống"},
        {L"input.dblclick", L"Nhấp đúp"},
        {L"input.gesture", L"Cử chỉ"},
        {L"gesture.none", L"(không có)"},
        {L"settings.keyprompt.gesture", L"Kéo bằng nút phải để gán cử chỉ chuột."},
        {L"kb.zoom_in_smooth", L"Phóng to mượt"},
        {L"kb.zoom_out_smooth", L"Thu nhỏ mượt"},
        {L"settings.keyconflict", L"Đầu vào này đã được gán cho thao tác trên. Gán lại?"},
        // Hộp thoại trợ giúp
        {L"help.title",         L"Trợ giúp - Cách sử dụng karikari"},
        {L"help.tab.basic",     L"Cơ bản"},
        {L"help.tab.view",      L"Chế độ xem"},
        {L"help.tab.tree",      L"Cây thư mục"},
        {L"help.tab.file",      L"Thao tác tệp"},
        {L"help.tab.settings",  L"Cài đặt"},
        {L"help.tab.about",     L"Giới thiệu"},
        {L"help.version",       L"Phiên bản 1.0.0"},
        {L"help.subtitle",      L"Trình xem ảnh, video và tệp nén"},
        {L"help.authorlabel",   L"Tác giả:"},
        {L"help.authorname",    L"shimao"},
        {L"help.desclabel",     L"Mô tả:"},
        {L"help.desc1",         L"Duyệt trực tiếp tệp nén ZIP/RAR/7z. Hỗ trợ xem trang đôi và phát video."},
        {L"help.desc2",         L""},
        {L"help.close",         L"Đóng"},
        {L"help.checkupdate",    L"Kiểm tra cập nhật"},
        {L"help.update.checking", L"Đang kiểm tra..."},
        {L"help.update.latest",  L"Bạn đang dùng phiên bản mới nhất"},
        {L"help.update.available", L"v%s khả dụng"},
        {L"update.popup", L"Đã có phiên bản mới %s.\nMở trang tải xuống?"},
        {L"help.update.error",   L"Không thể kiểm tra"},
        {L"help.update.download", L"Tải xuống"},
        {L"help.text.basic",
            L"■ Xem ảnh\r\n"
            L"  ・Chọn thư mục hoặc tệp nén từ cây hoặc danh sách tệp bên trái\r\n"
            L"  ・Sử dụng phím ← → hoặc con lăn chuột để lật trang\r\n"
            L"  ・Nhấn Home / End để đến trang đầu hoặc trang cuối\r\n"
            L"  ・“{settings.clickzones}” được bật sẵn (chuyển bằng nút con trỏ trên thanh công cụ trình xem). Ảnh được chia thành 13 vùng, mỗi vùng có thao tác riêng\r\n"
            L"  ・Bật “{settings.zonemore}” ở thẻ “{settings.tab.click}” để chia hàng trên và dưới thành 7, cột trái và phải thành trên / giữa / dưới, tổng cộng 20 vùng quanh mép (vùng mới ban đầu là “{settings.zone.none}”). Vùng mới để là “{settings.zone.none}” sẽ thuộc về nút giữa bên cạnh\r\n"
            L"  ・“Độ lớn vùng nhấp” ở thẻ “{settings.tab.click}” giúp thu hẹp cùng lúc vùng trái/phải và trên/dưới (5 đến 25%; 19 là mặc định; hình bên cạnh cho thấy độ lớn)\r\n"
            L"  ・Mặc định: trái/phải để lật trang (trái là trang sau), góc trên trái/phải đến trang cuối/trang đầu, giữa trên/dưới chuyển tệp nén hoặc thư mục trước/sau, các vùng phía trong hàng trên chạy “{kb.image_only}” và lên thư mục cha, hàng dưới mở giá sách, lịch sử, danh sách hình thu nhỏ và dấu sao\r\n"
            L"  ・Bật “{settings.reversepage}” sẽ đảo trái/phải cho lật trang và cho trang đầu/cuối\r\n"
            L"  ・Có thể đổi thao tác của từng vùng ngoài vùng giữa ở thẻ “{settings.tab.click}” của cài đặt (nhấp đúp vào vùng giữa để chuyển toàn màn hình)\r\n"
            L"  ・Các phím trong trợ giúp là mặc định. Đổi trong cài đặt, mục \"{settings.tab.shortcuts}\"\r\n"
            L"\r\n"
            L"■ Mở tệp nén\r\n"
            L"  ・Hỗ trợ tệp ZIP, 7z, RAR, TAR (cả tar.gz v.v.), CBZ, CBR, CB7, CBT và LZH\r\n"
            L"  ・Tệp PDF và EPUB dạng ảnh cũng mở như một cuốn sách, giống tệp nén\r\n"
            L"  ・Khi đang mở tệp nén, nhấn ↑ ↓ để đến tệp nén trước hoặc sau trong cùng thư mục\r\n"
            L"  ・Khi xem thư mục toàn màn hình, nhấn ↑ ↓ để đến thư mục trước hoặc sau\r\n"
            L"\r\n"
            L"■ Phát video và âm thanh\r\n"
            L"  ・Nhấn Space để chuyển đổi phát/tạm dừng\r\n"
            L"  ・Nhấn nút \"A\" trên thanh phát để bật/tắt tự động phát\r\n"
            L"  ・Nút lặp lại trên thanh phát lần lượt chuyển giữa tắt, lặp lại tệp này và phát tiếp video hoặc âm thanh kế tiếp trong cùng thư mục hoặc tệp nén. Nếu bật “{settings.wrap}”, sau tệp cuối sẽ quay về tệp đầu\r\n"
            L"\r\n"
            L"■ Hình thu nhỏ trong tệp nén\r\n"
            L"  ・Khi mở tệp nén, các ảnh bên trong hiện trước dưới dạng hình thu nhỏ ở bên phải. Nhấp vào một ảnh để xem trang đó\r\n"
            L"  ・Khi đang xem trang, nhấn \"{kb.nav_up}\" (Alt+↑) để quay lại danh sách hình thu nhỏ\r\n"
            L"  ・Lăn con lăn trong khi nhấn giữ, hoặc dùng Ctrl+con lăn, để đổi kích thước hình thu nhỏ\r\n"
            L"  ・Nút trên thanh công cụ của trình xem bật/tắt \"{settings.archivelist}\"\r\n"
            L"\r\n"
            L"■ Cử chỉ chuột\r\n"
            L"  ・Trên trình xem và danh sách hình thu nhỏ bên phải, giữ nút phải, di chuyển rồi thả ra\r\n"
            L"  ・← {kb.nav_back}　→ {kb.nav_forward}　↑ {kb.prev_archive}　↓ {kb.next_archive}　↑↓ {kb.nav_up}　↓← {kb.last_page}　↓→ {kb.first_page}\r\n"
            L"  ・Nhấn Esc hoặc nhấp chuột trái khi đang vẽ để hủy\r\n"
            L"  ・Trong thẻ \"{settings.tab.gesture}\" của Cài đặt, bạn có thể đổi cử chỉ hoặc vẽ bằng cả nút trái\r\n"},
        {L"help.text.view",
            L"■ Xem trang đôi\r\n"
            L"  ・Ở chế độ tự động, ảnh dọc hiển thị trang đôi, ảnh ngang hiển thị đơn\r\n"
            L"  ・Nhấn 1 cho Đơn, 2 cho Đôi, 3 cho Tự động\r\n"
            L"  ・{kb.binding} (B): {kb.bind_ltr} / {kb.bind_rtl}\r\n"
            L"\r\n"
            L"■ Thu phóng\r\n"
            L"  ・Giữ Ctrl và cuộn con lăn chuột để thu phóng mượt mà\r\n"
            L"  ・Bạn cũng có thể thu phóng mượt mà bằng cách vừa nhấn giữ vừa cuộn con lăn\r\n"
            L"  ・Nhấn Ctrl+0 để đặt thu phóng về 100%. Để xem kích thước thật, dùng \"{kb.original}\"\r\n"
            L"  ・Nút khóa cạnh mức thu phóng bật/tắt \"{settings.keepzoom}\" (nhấp chuột phải vào mức thu phóng cũng vậy)\r\n"
            L"\r\n"
            L"■ Xoay\r\n"
            L"  ・Xoay ảnh bằng nút thanh công cụ hoặc Ctrl+R\r\n"
            L"  ・Góc xoay được giữ khi chuyển trang trong cùng một sách hoặc thư mục (tắt bằng “{settings.keeprotation}” trong phần cài đặt). Không thể xoay khi đang hiện hai trang\r\n"
            L"\r\n"
            L"■ Toàn màn hình\r\n"
            L"  ・Nhấn F11 để chuyển đổi toàn màn hình\r\n"
            L"  ・Nhấn Esc để quay lại chế độ bình thường\r\n"
            L"  ・{menu.simple_mode} (X): ẩn các thanh, chỉ giữ thanh bên\r\n"
            L"  ・Nút bên phải thanh điều hướng, có hình cửa sổ với ngăn dưới, chỉ ẩn danh sách tệp và mở rộng cây xuống tận dưới. Nhấn lại để hiện lại. Vẫn lật trang được như thường\r\n"
            L"  ・Nút bên cạnh, có hình cửa sổ với ngăn trên, chỉ ẩn thanh công cụ trình xem. Nhấn lại để hiện lại\r\n"
            L"  ・Nhấp đúp cũng chuyển đổi toàn màn hình (ở vùng đã gán thao tác sẽ chạy thao tác đó; mặc định chỉ vùng giữa chuyển toàn màn hình)\r\n"
            L"\r\n"
            L"■ Các thanh\r\n"
            L"  ・Trong \"{settings.display}\" của Cài đặt, bạn có thể ẩn thanh địa chỉ và thanh trạng thái\r\n"
            L"  ・Thanh địa chỉ (nơi gõ đường dẫn để chuyển tới) ban đầu bị ẩn. Bật “{settings.showaddress}” để hiện nó\r\n"
            L"  ・Bật \"{settings.autohidetoolbar}\" ở đó để thanh công cụ chỉ hiện khi đưa con trỏ lên trên cùng khung bên phải; ảnh sẽ lấp đầy cả khung\r\n"
            L"\r\n"
            L"■ Thanh trang\r\n"
            L"  ・Đưa con trỏ xuống dưới cùng trình xem để hiện thanh trang. Nhấp hoặc kéo để đến trang đó; ảnh nhỏ và số trang sẽ hiện ra\r\n"
            L"  ・Tắt bằng “{settings.pagegauge}” ở thẻ “{settings.display}” của cài đặt\r\n"
            L"  ・Bật “{settings.pagegaugealways}” để luôn có một thanh mỏng kèm số trang bên dưới ảnh. Ảnh được đặt vừa phía trên nên không bị che. Thanh không hiện khi xem video hoặc khi chỉ có một ảnh\r\n"
            L"\r\n"
            L"■ Ẩn con trỏ\r\n"
            L"  ・Nếu không di chuyển chuột trên ảnh trong 3 giây, con trỏ và chỉ dẫn vùng nhấp sẽ biến mất. Di chuyển chuột để hiện lại. Vẫn có thể nhấp và dùng con lăn khi con trỏ đang ẩn\r\n"
            L"  ・Tắt bằng “{settings.hidecursor}” ở thẻ “{settings.display}” của cài đặt\r\n"
            L"\r\n"
            L"■ Cảm ứng\r\n"
            L"  ・Chụm hai ngón để thu phóng, vuốt ngang để sang trang trước/sau, kéo để di chuyển ảnh khi phóng to\r\n"
            L"\r\n"
            L"■ Tự lật trang\r\n"
            L"  ・Bắt đầu hoặc dừng bằng nút phát trên thanh công cụ trình xem hoặc phím A. Nhấp chuột phải vào nút để chọn khoảng thời gian (1 đến 60 giây)\r\n"
            L"  ・Bật “Ngẫu nhiên” trong menu để mỗi lần hiện một trang ngẫu nhiên trong thư mục hoặc tệp nén hiện tại (có thể lặp lại và không dừng). Khi lật trang bằng tay vẫn theo thứ tự thường\r\n"
            L"  ・Khi tự lật trang, chức năng vẫn tiếp tục và thời gian chờ được tính lại. Ở cuối sách sẽ theo “{settings.wrap}” (tắt thì dừng)\r\n"
            L"  ・Sẽ chờ ở trang video, âm thanh và khi đang hiện danh sách hình thu nhỏ\r\n"
            L"\r\n"
            L"■ {corr.title}\r\n"
            L"  ・Nhấn E, hoặc “{settings.correction.open}” ở mục “{corr.title}” trong thẻ “{settings.display}” của cài đặt, để mở cửa sổ. Bạn vẫn lật trang được khi cửa sổ đang mở và thay đổi hiện ngay. Tệp gốc không bị thay đổi\r\n"
            L"  ・Chọn “{corr.preset}” gần nhất rồi chỉnh bằng thanh trượt. Nhấp chuột phải vào thanh trượt để trả mục đó về giá trị ban đầu. “{corr.save}” giữ lại thiết lập của bạn\r\n"
            L"  ・Shift+E để bật hoặc tắt. Khi chọn “{corr.own}”, giá trị của sách đó được nhớ riêng\r\n"
            L"  ・Nút trên thanh công cụ ban đầu bị ẩn (có thể hiện khi chỉnh sửa thanh công cụ). Không áp dụng cho video và ảnh thu nhỏ\r\n"
            L"\r\n"
            L"■ {settings.aiupscale}\r\n"
            L"  ・AI được dùng là “waifu2x”. Được huấn luyện bằng nhiều tranh minh họa, AI vẽ lại ảnh với chiều rộng và chiều cao gấp đôi, làm rõ nét và chữ bị mờ, và khử nhiễu JPEG. AI này dành cho manga và tranh minh họa; ảnh chụp có thể mất chi tiết bề mặt\r\n"
            L"  ・Chỉ có tác dụng với ảnh hiển thị lớn hơn kích thước gốc. Với ảnh nhỏ, hãy bật “{settings.enlarge}” hoặc phóng to. Ảnh lớn hơn màn hình được hiển thị thu nhỏ nên không thay đổi\r\n"
            L"  ・Ảnh thường hiện trước và được thay khi có kết quả. AI chạy trên GPU của PC này, không gửi gì qua internet. Cần GPU hỗ trợ Vulkan. Tệp gốc không thay đổi\r\n"
            L"  ・Không có tác dụng với PDF, video, ảnh động, ảnh có phần trong suốt và ảnh trên khoảng 4,2 megapixel. Gán phím ở thẻ “{settings.tab.shortcuts}” của cài đặt để so sánh khi bật và tắt\r\n"
            L"\r\n"
            L"■ Tách / gắn lại trình xem\r\n"
            L"  ・Nút ở đầu phải thanh công cụ trình xem tách trình xem ra cửa sổ riêng. Đóng cửa sổ đó để gắn lại. Trong cửa sổ đó, thanh công cụ chỉ hiện khi đưa con trỏ lên trên cùng. Bật “{settings.detachedtoolbar}” ở thẻ “{settings.display}” của cài đặt để thanh luôn hiện (trừ khi xem video và toàn màn hình)\r\n"},
        {L"help.text.tree",
            L"■ Bốn chế độ\r\n"
            L"  ・Chế độ bình thường: Hiển thị mục yêu thích, thư mục thường dùng và ổ đĩa\r\n"
            L"  ・Chế độ kệ sách: Chỉ hiển thị tệp nén và thư mục bạn đã đăng ký\r\n"
            L"    Có thể tạo tủ sách để sắp xếp\r\n"
            L"  ・Chế độ lịch sử: Liệt kê tệp nén, video và âm thanh đã mở, mới nhất trước\r\n"
            L"  ・Chế độ ★: Hiển thị các mục đã xếp hạng, nhóm theo số sao\r\n"
            L"  ・Ở chế độ đơn giản, các nút nhỏ phía trên cây thư mục dùng để chuyển chế độ, mở cài đặt và có thể hiện thanh công cụ trình xem\r\n"
            L"  ・Ở chế độ đơn giản khi ẩn thanh bên, có thể ẩn luôn hàng nút nhỏ (cài đặt). Đưa con trỏ lên mép trên cửa sổ để hiện\r\n"
            L"  ・⤒ {ui.treetop}　○ {ui.treereveal}　⤓ {ui.treebottom}\r\n"
            L"\r\n"
            L"■ Mục yêu thích\r\n"
            L"  ・Nhấp chuột phải vào thư mục hoặc tệp nén và chọn \"{ctx.addfav}\"\r\n"
            L"  ・Để bỏ, nhấp chuột phải và chọn \"{ctx.removefav}\" (tệp không bị xóa)\r\n"
            L"\r\n"
            L"■ Kệ sách\r\n"
            L"  ・Nhấp chuột phải và chọn \"{ctx.addshelf}\" để thêm vào một tủ sách\r\n"
            L"  ・Nhấp chuột phải vào thư mục và chọn \"{ctx.shelfascat}\" để thêm\r\n"
            L"    cùng lúc các thư mục, tệp nén và ảnh bên trong\r\n"
            L"  ・Kệ tạo theo cách này đi theo thư mục: khi nội dung thay đổi, kệ sẽ được cập nhật vào lần hiển thị tiếp theo\r\n"
            L"\r\n"
            L"■ Xếp hạng sao (1–5)\r\n"
            L"  ・Đưa con trỏ lên năm ngôi sao trên thanh công cụ trình xem rồi nhấp để xếp hạng sách hoặc ảnh đang xem. Nhấp lại cùng số sao để xóa (cũng có thể dùng Ctrl+1 đến 5 hoặc nhấp chuột phải, “{ctx.rate}”)\r\n"
            L"  ・Nút ★ trên thanh điều hướng hiển thị màn hình ★: giống tủ sách, mỗi mức sao là một kệ. Nhấp vào một mục để mở tại vị trí gốc. Với tệp nén hoặc PDF, cả tệp được xếp hạng\r\n"
            L"  ・Tắt bằng “{settings.starrating}” trong thẻ “{settings.display}” của phần cài đặt. Các xếp hạng vẫn được giữ lại\r\n"
            L"\r\n"
            L"■ NAS và máy tính khác (mạng)\r\n"
            L"  ・Mở “{tree.network}” bên dưới các ổ đĩa trong cây để xem các NAS và máy tính trong mạng của bạn (có thể mất khoảng 30 giây để tìm thấy tất cả)\r\n"
            L"  ・Nếu không thấy thiết bị của bạn, hãy nhấp “{net.add}” rồi nhập tên hoặc địa chỉ IP. Để xóa, nhấp chuột phải và chọn “{net.remove}”\r\n"
            L"  ・Nếu cần mật khẩu, Windows sẽ hỏi. Mật khẩu không được lưu trong cài đặt của karikari\r\n"
            L"  ・Nếu hiện “{net.offline}”, hãy thu gọn mục đó rồi mở lại để thử lại\r\n"
            L"\r\n"
            L"■ Lọc cây thư mục\r\n"
            L"  ・Gõ vào ô ở hàng tiêu đề để chỉ giữ lại các mục có tên chứa chữ đó\r\n"
            L"  ・Chế độ bình thường: Tìm trong các thư mục đang mở (không tìm trong thư mục đã đóng)\r\n"
            L"  ・Chế độ kệ sách: Tìm trong tất cả tủ sách và sách bên trong\r\n"
            L"  ・Mục khớp được in đậm. Xóa trống ô để quay lại\r\n"
            L"  ・Khi đổi chế độ, ô sẽ được xóa trống\r\n"},
        {L"help.text.file",
            L"■ Danh sách tệp\r\n"
            L"  ・Sử dụng nút phía trên để chuyển giữa dạng danh sách và lưới (hình thu nhỏ)\r\n"
            L"  ・Ở dạng lưới, dùng Ctrl+con lăn, hoặc vừa nhấn vừa xoay con lăn, để đổi kích thước hình thu nhỏ\r\n"
            L"  ・{nav.hover} (P): hiện khi trỏ chuột vào ảnh hoặc tệp nén\r\n"
            L"\r\n"
            L"■ Đổi tên\r\n"
            L"  ・Chọn tệp hoặc thư mục và nhấn F2 để sửa tên\r\n"
            L"\r\n"
            L"■ Xóa tệp\r\n"
            L"  ・Nhấn Delete hoặc dùng menu chuột phải để xóa\r\n"
            L"  ・Tệp đã xóa được chuyển vào Thùng rác. Nơi không có Thùng rác (như ổ mạng),\r\n"
            L"    sẽ hỏi trước khi xóa vĩnh viễn\r\n"
            L"\r\n"
            L"■ Lọc tệp\r\n"
            L"  ・Nhập văn bản vào ô phía trên danh sách tệp\r\n"
            L"    để chỉ hiển thị tệp phù hợp\r\n"
            L"\r\n"
            L"■ Tìm trong thư mục con (lọc sâu)\r\n"
            L"  ・Nhấn nút kính lúp bên phải ô lọc của cây (Ctrl+Shift+F) để ô lọc tìm sâu. Nhấn lại để trở về\r\n"
            L"  ・Nhập một phần tên rồi nhấn Enter để duyệt mọi thư mục dưới thư mục đang chọn trên cây (không tìm bên trong tệp nén)\r\n"
            L"  ・Cây chỉ còn đường dẫn tới thư mục đó và các thư mục, tệp nén, ảnh, video có tên khớp, in đậm\r\n"
            L"  ・Nhấp một dòng để mở như cây thường (ảnh sẽ mở thư mục của nó và hiện ảnh)\r\n"
            L"  ・Nhấp chuột phải vào thư mục và chọn “Tìm trong thư mục này…” để tìm từ đó\r\n"
            L"  ・Các từ cách nhau bằng dấu cách đều phải có trong tên. Esc để dừng; xóa trống ô để trả lại cây\r\n"},
        {L"help.text.settings",
            L"  ・Ngôn ngữ và giao diện ({settings.theme.light} / {settings.theme.dark}) đổi ngay khi chọn\r\n"
            L"    và được lưu khi nhấn \"{settings.ok}\"\r\n"
            L"  ・Các cài đặt khác có hiệu lực khi nhấn \"{settings.ok}\"\r\n"
            L"\r\n"
            L"■ Đổi phím tắt\r\n"
            L"  ・Tùy chỉnh tất cả phím trong tab \"{settings.tab.shortcuts}\" của cài đặt\r\n"
            L"  ・Có thể gán nhiều phím cho một thao tác\r\n"
            L"  ・Có thể gán nút chuột, con lăn, F13-F24 và phím đa phương tiện\r\n"
            L"\r\n"
            L"■ Đổi cử chỉ chuột\r\n"
            L"  ・Thêm, sửa và xóa cử chỉ trong thẻ \"{settings.tab.gesture}\". Vẽ trực tiếp hoặc dùng các nút mũi tên\r\n"
            L"  ・Cũng có thể chọn nút (phải hoặc trái), có hiện vệt hay không và màu của vệt\r\n"
            L"  ・Menu chuột phải ở khung phải (trình xem và danh sách) mặc định tắt. Có thể bật trong thẻ này\r\n"
            L"\r\n"
            L"■ Chọn và sắp xếp nút trên thanh công cụ\r\n"
            L"  ・Nhấn “{toolbar.edit}” ở mục “{settings.toolbarbuttons}” trong thẻ “{settings.display}”. Cài đặt được lưu và đóng lại, rồi bắt đầu chỉnh sửa\r\n"
            L"  ・Kéo các nút để di chuyển. Nhấp chuột phải vào thanh công cụ để hiện hoặc ẩn nút (“{toolbar.reset}” cũng ở đó)\r\n"
            L"  ・Khi xong, nhấn “{toolbar.done}” hoặc phím Esc\r\n"},
    };
}

static void LoadTh()
{
    g_strings = {
        {L"tree.desktop",    L"เดสก์ท็อป"},
        {L"tree.downloads",  L"ดาวน์โหลด"},
        {L"tree.documents",  L"เอกสาร"},
        {L"tree.pictures",   L"รูปภาพ"},
        {L"tree.videos",     L"วิดีโอ"},
        {L"tree.music",      L"เพลง"},
        {L"tree.localdisk",  L"ดิสก์ภายใน"},
        {L"tree.network", L"เครือข่าย"},
        {L"net.searching", L"กำลังค้นหา…"},
        {L"net.none", L"ไม่พบ"},
        {L"net.add", L"เพิ่ม NAS หรือโฟลเดอร์ที่แชร์…"},
        {L"net.rescan", L"ค้นหาอีกครั้ง"},
        {L"net.remove", L"นำออกจากรายการ"},
        {L"net.addtitle", L"เพิ่ม NAS หรือโฟลเดอร์ที่แชร์"},
        {L"net.prompt", L"ชื่อหรือที่อยู่ IP ของ NAS (เช่น 192.168.1.10)"},
        {L"net.badname", L"ใช้ชื่อนี้ไม่ได้"},
        {L"net.offline", L"เชื่อมต่อไม่ได้"},
        {L"net.denied", L"เข้าถึงไม่ได้"},
        {L"list.name",       L"ชื่อ"},
        {L"list.size",       L"ขนาด"},
        {L"list.type",       L"ประเภท"},
        {L"list.date",       L"วันที่แก้ไข"},
        {L"list.filter",     L"ตัวกรอง"},
        {L"type.folder",     L"โฟลเดอร์"},
        {L"type.file",       L"ไฟล์"},
        {L"type.jpeg",       L"ภาพ JPEG"},
        {L"type.png",        L"ภาพ PNG"},
        {L"type.svg",        L"ภาพ SVG"},
        {L"type.psd",        L"ภาพ PSD"},
        {L"type.gif",        L"ภาพ GIF"},
        {L"type.bmp",        L"ภาพ BMP"},
        {L"type.webp",       L"ภาพ WebP"},
        {L"type.avif",       L"ภาพ AVIF"},
        {L"type.tiff",       L"ภาพ TIFF"},
        {L"type.ico",        L"ไอคอน"},
        {L"type.zip",        L"ไฟล์ ZIP"},
        {L"type.7z",         L"ไฟล์ 7z"},
        {L"type.rar",        L"ไฟล์ RAR"},
        {L"type.lzh",        L"ไฟล์ LZH"},
        {L"type.pdf",        L"เอกสาร PDF"},
        {L"type.epub",       L"หนังสืออิเล็กทรอนิกส์ EPUB"},
        {L"ctx.fullscreen",      L"เต็มหน้าจอ"},
        {L"ctx.copyimage",       L"คัดลอกภาพ"},
        {L"ctx.copypath",        L"คัดลอกเส้นทาง"},
        {L"ctx.copyparentpath",  L"คัดลอกเส้นทางโฟลเดอร์หลัก"},
        {L"ctx.openassoc",       L"เปิดด้วยแอปเริ่มต้น"},
        {L"ctx.explorer",        L"แสดงใน Explorer"},
        {L"ctx.addfav",          L"เพิ่มในรายการโปรด"},
        {L"ctx.removefav",       L"ลบจากรายการโปรด"},
        {L"ctx.removehistory",   L"ลบออกจากประวัติ"},
        {L"ui.stars",          L"ติดดาว"},
        {L"settings.toolbarbuttons", L"เปลี่ยนปุ่มด้านบนของหน้าจอ"},
        {L"toolbar.edit", L"เปลี่ยน..."},
        {L"corr.title", L"ปรับแต่งภาพ"},
        {L"corr.on", L"ใช้การปรับแต่ง"},
        {L"corr.own", L"ใช้ค่าเฉพาะสำหรับหนังสือเล่มนี้"},
        {L"corr.preset", L"ชุดค่า"},
        {L"corr.preset.custom", L"(ปรับเอง)"},
        {L"corr.preset.none", L"ไม่ปรับแต่ง"},
        {L"corr.preset.line", L"ทำให้เส้นจางคมชัด"},
        {L"corr.preset.yellow", L"หนังสือเหลือง"},
        {L"corr.preset.dark", L"สแกนมืด"},
        {L"corr.preset.night", L"อ่านกลางคืน"},
        {L"corr.save", L"บันทึก..."},
        {L"corr.savename", L"ชื่อชุดค่า"},
        {L"corr.delete", L"ลบ"},
        {L"corr.tab.basic", L"พื้นฐาน"},
        {L"corr.tab.color", L"สี"},
        {L"corr.tab.tone", L"ความสว่าง"},
        {L"corr.tab.edge", L"เส้นขอบ"},
        {L"corr.auto", L"อัตโนมัติ"},
        {L"corr.brightness", L"ความสว่าง"},
        {L"corr.contrast", L"คอนทราสต์"},
        {L"corr.sharpen", L"ความคมชัด"},
        {L"corr.gray", L"ขาวดำ"},
        {L"corr.tone", L"สี"},
        {L"corr.tone.color", L"เหมือนเดิม"},
        {L"corr.tone.gray", L"ขาวดำ"},
        {L"corr.tone.sepia", L"ซีเปีย"},
        {L"corr.paper", L"ลดความเหลือง"},
        {L"corr.temperature", L"อุณหภูมิสี"},
        {L"corr.saturation", L"ความอิ่มสี"},
        {L"corr.invert", L"กลับสว่างเป็นมืด"},
        {L"corr.gamma", L"แกมมา"},
        {L"corr.inblack", L"จุดดำเข้า"},
        {L"corr.inwhite", L"จุดขาวเข้า"},
        {L"corr.outblack", L"จุดดำออก"},
        {L"corr.outwhite", L"จุดขาวออก"},
        {L"corr.curve", L"เส้นโค้งโทน"},
        {L"corr.ch.all", L"ทั้งหมด"},
        {L"corr.ch.red", L"แดง"},
        {L"corr.ch.green", L"เขียว"},
        {L"corr.ch.blue", L"น้ำเงิน"},
        {L"corr.curvereset", L"รีเซ็ตเส้นโค้ง"},
        {L"corr.curvenote", L"คลิกที่เส้นเพื่อเพิ่มจุด ลากเพื่อย้าย คลิกขวาที่จุดเพื่อลบ รูปสีเทาคือการกระจายความสว่างของหน้าปัจจุบัน"},
        {L"corr.radius", L"รัศมี"},
        {L"corr.threshold", L"เกณฑ์"},
        {L"corr.blur", L"เบลอ"},
        {L"corr.compare", L"กดค้างเพื่อดูภาพเดิม"},
        {L"corr.reset", L"คืนค่าเดิม"},
        {L"corr.close", L"ปิด"},
        {L"settings.correction.open", L"เปิด..."},
        {L"kb.correction", L"หน้าต่างปรับแต่งภาพ"},
        {L"kb.correction_toggle", L"เปิด/ปิดการปรับแต่งภาพ"},
        {L"settings.toolbarbuttons.note", L"ซ่อนปุ่มที่ไม่ใช้หรือเปลี่ยนลำดับได้ เมื่อกด หน้าต่างนี้จะปิด (บันทึกการตั้งค่าที่เปลี่ยนไว้) และวิธีทำจะแสดงบนหน้าจอ"},
        {L"settings.correction.note", L"ทำให้เส้นจาง หน้าที่เหลือง และภาพสแกนที่มืดดูง่ายขึ้น ไฟล์ต้นฉบับจะไม่ถูกแก้ไข"},
        {L"toolbar.help.title", L"กำลังแก้ไขปุ่มบนแถบเครื่องมือ"},
        {L"toolbar.help", L"• ย้าย: ลากปุ่มด้วยเมาส์ซ้าย (ย้ายไปฝั่งไหนก็ได้)\n• ซ่อน / แสดง: คลิกขวาที่แถบเครื่องมือแล้วเปลี่ยนเครื่องหมายถูก\n• คืนค่าเดิม: \"คืนค่าปุ่มเริ่มต้น\" ในเมนูคลิกขวา\n\nเมื่อเสร็จแล้ว กดปุ่มด้านล่างหรือปุ่ม Esc"},
        {L"toolbar.done", L"จบการแก้ไข"},
        {L"toolbar.zoomnumber", L"ตัวเลขเปอร์เซ็นต์การซูม"},
        {L"toolbar.pagenumber", L"หมายเลขหน้า"},
        {L"toolbar.reset", L"คืนค่าปุ่มเริ่มต้น"},
        {L"toolbar.arrangetip", L"ลากเพื่อจัดเรียง คลิกขวาเพื่อแสดงหรือซ่อน (กด Esc เพื่อจบ)"},
        {L"viewer.detach",     L"แยกตัวแสดงภาพออกเป็นหน้าต่างของตัวเอง"},
        {L"viewer.attach",     L"นำตัวแสดงภาพกลับเข้าหน้าต่างหลัก"},
        {L"ctx.removestar",    L"เอาดาวออก"},
        {L"stars.unrated", L"ยังไม่ได้ให้คะแนน"},
        {L"ctx.rate", L"ให้คะแนน"},
        {L"ctx.rateclear", L"ล้างคะแนน"},
        {L"status.ratingRemoved", L"ล้างคะแนนแล้ว"},
        {L"stars.empty",       L"ยังไม่มีรายการ (ให้คะแนนได้ด้วยดาวด้านบนตัวแสดงภาพ)"},
        {L"history.empty",     L"ยังไม่มีประวัติ"},
        {L"dlg.starsclear",    L"เอาดาวออกทั้งหมด?"},
        {L"ctx.removemissingstars", L"เอาดาวที่หาไม่พบออก (%d)"},
        {L"dlg.removemissingstars", L"เอาดาว %d รายการที่หาไฟล์ไม่พบออก?"},
        {L"shelf.empty",         L"ชั้นหนังสือนี้ยังไม่มีหนังสือ"},
        {L"shelf.books",         L"%d เล่ม"},
        {L"folder.empty",        L"โฟลเดอร์นี้ว่างเปล่า"},
        {L"shelf.none",          L"ยังไม่มีชั้นหนังสือ"},
        {L"ctx.rename",          L"เปลี่ยนชื่อ"},
        {L"ctx.delete",          L"ลบ"},
        {L"ctx.properties",      L"คุณสมบัติ"},
        {L"open.media", L"ภาพ ไฟล์บีบอัด วิดีโอ และเสียง"},
        {L"open.all", L"ไฟล์ทั้งหมด"},
        {L"dlg.confirm",    L"ยืนยัน"},
        {L"dlg.delete",     L"ลบ \"%s\" หรือไม่?"},
        {L"dlg.settings",   L"การตั้งค่า"},
        {L"status.cantplay",     L"ไม่สามารถเล่นได้ (วาง libmpv-2.dll)"},
        {L"status.cantopen",     L"ไม่สามารถเปิดไฟล์ได้ (ไม่พบ 7z.dll)"},
        {L"notice.extract",      L"โปรดแตกไฟล์ zip ทั้งหมดก่อนเรียกใช้\n\nหากเรียกใช้จากภายในไฟล์ zip จะโหลดไฟล์ที่จำเป็นไม่ได้ เปิดไฟล์บีบอัดและวิดีโอไม่ได้ และการตั้งค่าจะไม่ถูกเก็บไว้"},
        {L"notice.missing",      L"โหลดไฟล์ที่จำเป็นไม่ได้ จึงเปิดไฟล์บีบอัดไม่ได้\nโปรดวางไว้ในโฟลเดอร์เดียวกับ karikari.exe"},
        {L"status.loading",      L"กำลังโหลด..."},
        {L"status.loadfailed", L"โหลดรูปภาพไม่ได้ (เสียหายหรือไม่รองรับ)"},
        {L"status.encrypted", L"ไม่รองรับไฟล์บีบอัดที่มีรหัสผ่าน"},
        {L"status.nofiles", L"ไม่มีไฟล์ที่แสดงได้"},
        {L"status.notfound", L"ไม่พบไฟล์"},
        {L"viewer.zone.prevpage", L"หน้าก่อนหน้า"},
        {L"viewer.zone.nextpage", L"หน้าถัดไป"},
        {L"viewer.zone.prevbook", L"ไฟล์บีบอัดก่อนหน้า"},
        {L"viewer.zone.nextbook", L"ไฟล์บีบอัดถัดไป"},
        {L"viewer.zone.prevfolder", L"โฟลเดอร์ก่อนหน้า"},
        {L"viewer.zone.nextfolder", L"โฟลเดอร์ถัดไป"},
        {L"status.nospace", L"พื้นที่ดิสก์ไม่พอสำหรับเปิดไฟล์บีบอัดด้านใน"},
        {L"nav.history",    L"ประวัติ"},
        {L"nav.favorites",  L"รายการโปรด"},
        {L"ui.folder",      L"โฟลเดอร์"},
        {L"ui.treetop",     L"ไปบนสุด"},
        {L"ui.treebottom",  L"ไปล่างสุด"},
        {L"ui.treereveal",  L"แสดงตำแหน่งปัจจุบัน"},
        {L"ui.address",     L" ที่อยู่(A)"},
        {L"ui.bookshelf",   L"ชั้นหนังสือ"},
        {L"ui.history",     L"ประวัติ"},
        {L"ui.settings",    L"การตั้งค่า"},
        {L"ui.help",        L"ช่วยเหลือ"},
        {L"nav.back",       L"ย้อนกลับ"},
        {L"nav.forward",    L"ไปข้างหน้า"},
        {L"nav.up",         L"ขึ้น"},
        {L"nav.simple_viewertb", L"แสดงแถบเครื่องมือตัวแสดง (โหมดเรียบง่าย)"},
        {L"nav.refresh",    L"รีเฟรช"},
        {L"nav.list",       L"รายการ"},
        {L"nav.grid",       L"ตาราง"},
        {L"nav.hover",      L"แสดงตัวอย่าง"},
        {L"nav.toggle_bars", L"ซ่อนแถบ"},
        {L"nav.toggle_sidebar", L"ซ่อนแถบด้านข้าง"},
        {L"nav.toggle_viewertb", L"ซ่อนแถบเครื่องมือตัวแสดงภาพ"},
        {L"nav.toggle_navbar", L"ซ่อนแถบนำทาง"},
        {L"nav.toggle_addressbar", L"แสดง/ซ่อนแถบที่อยู่"},
        {L"menu.open",        L"เปิด..."},
        {L"menu.open_folder", L"เปิดโฟลเดอร์..."},
        {L"menu.simple_mode", L"โหมดเรียบง่าย"},
        {L"kb.fit_window",  L"พอดีหน้าต่าง"},
        {L"kb.fit_width",   L"พอดีความกว้าง"},
        {L"kb.fit_height",  L"พอดีความสูง"},
        {L"kb.original",    L"ขนาดจริง"},
        {L"kb.zoom_in",     L"ขยาย"},
        {L"kb.zoom_out",    L"ย่อ"},
        {L"kb.view_auto",   L"อัตโนมัติ"},
        {L"kb.view_single", L"หน้าเดียว"},
        {L"kb.view_spread", L"สองหน้า"},
        {L"kb.binding",     L"ทิศทางการเข้าเล่ม"},
        {L"kb.rotate",      L"หมุนตามเข็มนาฬิกา"},
        {L"kb.prev_page",      L"หน้าก่อน"},
        {L"kb.next_page",      L"หน้าต่อไป"},
        {L"kb.first_page",     L"หน้าแรก"},
        {L"kb.last_page",      L"หน้าสุดท้าย"},
        {L"kb.prev_archive",   L"ไฟล์ก่อน"},
        {L"kb.next_archive",   L"ไฟล์ต่อไป"},
        {L"kb.nav_back",       L"ย้อนกลับ"},
        {L"kb.nav_forward",    L"ไปข้างหน้า"},
        {L"kb.nav_up",         L"โฟลเดอร์แม่"},
        {L"kb.open_item",      L"เปิด/ขยาย"},
        {L"kb.fullscreen",     L"เต็มจอ"},
        {L"kb.zoom_reset",     L"รีเซ็ตซูม"},
        {L"kb.copy_image",     L"คัดลอกภาพ"},
        {L"kb.rotate_ccw",     L"หมุนทวนเข็มนาฬิกา"},
        {L"kb.rename",         L"เปลี่ยนชื่อ"},
        {L"kb.delete_file",    L"ลบไฟล์"},
        {L"kb.play_pause",     L"เล่น/หยุด"},
        {L"kb.refresh",        L"รีเฟรช"},
        {L"kb.help",           L"ช่วยเหลือ"},
        {L"kb.escape",         L"ออกจากเต็มจอ"},
        {L"kb.bookshelf",      L"สลับชั้นหนังสือ"},
        {L"kb.history",        L"สลับประวัติ"},
        {L"kb.stars",         L"สลับรายการติดดาว"},
        {L"kb.keep_zoom",     L"คงระดับการซูม"},
        {L"kb.simple_viewer_toolbar", L"แสดงแถบเครื่องมือตัวแสดง (โหมดเรียบง่าย)"},
        {L"kb.list_view",      L"มุมมองรายการ"},
        {L"kb.grid_view",      L"มุมมองตาราง"},
        {L"kb.hover_preview",  L"แสดงตัวอย่างเมื่อโฮเวอร์"},
        {L"kb.settings",       L"ตั้งค่า"},
        {L"kb.view_cycle",     L"สลับโหมดแสดง"},
        {L"kb.image_only",    L"แสดงเฉพาะภาพ (โหมดเรียบง่าย + ซ่อนแถบข้าง)"},
        {L"kb.page_list",     L"รายการภาพย่อ"},
        {L"kb.search",     L"กรองแบบลึก"},
        {L"ui.search",     L"กรองแบบลึก (ค้นในโฟลเดอร์ย่อย)"},
        {L"search.cue",     L"ค้นลึกใต้ “%s”…"},
        {L"search.running",     L"กำลังค้นหา…"},
        {L"search.count",     L"พบ %d รายการ"},
        {L"search.limit",     L"พบ %d รายการ (สูงสุด)"},
        {L"ctx.searchhere",     L"ค้นหาในโฟลเดอร์นี้…"},
        {L"kb.slideshow",     L"เปลี่ยนหน้าอัตโนมัติ"},
        {L"kb.detach_viewer",  L"แยก / นำกลับตัวแสดงภาพ"},
        {L"kb.rate_1", L"ให้ 1 ดาว"},
        {L"kb.rate_2", L"ให้ 2 ดาว"},
        {L"kb.rate_3", L"ให้ 3 ดาว"},
        {L"kb.rate_4", L"ให้ 4 ดาว"},
        {L"kb.rate_5", L"ให้ 5 ดาว"},
        {L"kb.slideshow_shuffle",     L"สุ่มเปลี่ยนหน้าอัตโนมัติ"},
        {L"slideshow.shuffle",     L"สุ่ม"},
        {L"slideshow.interval",     L"ช่วงเวลาเปลี่ยนหน้าอัตโนมัติ"},
        {L"slideshow.seconds",     L"%d วินาที"},
        {L"slideshow.second1",     L"%d วินาที"},
        {L"slideshow.tip",     L"คลิกขวาเพื่อเลือกช่วงเวลา"},
        {L"kb.bind_ltr",       L"เย็บสันซ้าย"},
        {L"kb.bind_rtl",       L"เย็บสันขวา"},
        {L"ctx.addshelf",       L"เพิ่มในชั้นหนังสือ"},
        {L"ctx.removeshelf",    L"ลบออกจากชั้นหนังสือ"},
        {L"ctx.newshelf",       L"สร้างชั้นหนังสือใหม่..."},
        {L"ctx.shelfascat",     L"เพิ่มโฟลเดอร์เป็นชั้นหนังสือ"},
        {L"ctx.shelfname",      L"สร้างชั้นหนังสือใหม่"},
        {L"ctx.shelfprompt",    L"กรอกชื่อชั้นหนังสือ:"},
        {L"ctx.deleteshelf",    L"ลบชั้นหนังสือนี้"},
        {L"sort.asc",           L"น้อยไปมาก"},
        {L"sort.desc",          L"มากไปน้อย"},
        {L"ui.clearall",        L"ลบทั้งหมด"},
        {L"ui.renamethis",      L"เปลี่ยนชื่อ"},
        {L"ui.filter",          L"ตัวกรอง..."},
        {L"edit.undo", L"เลิกทำ"},
        {L"edit.cut", L"ตัด"},
        {L"edit.copy", L"คัดลอก"},
        {L"edit.paste", L"วาง"},
        {L"edit.delete", L"ลบ"},
        {L"edit.selectall", L"เลือกทั้งหมด"},
        {L"drive.network",      L"ไดรฟ์เครือข่าย"},
        {L"drive.removable",    L"ดิสก์แบบถอดได้"},
        {L"drive.cdrom",        L"ไดรฟ์ CD/DVD"},
        {L"drive.local",        L"ดิสก์ภายใน"},
        {L"media.repeat.off",   L"เล่นซ้ำ: ปิด"},
        {L"media.repeat.one",   L"เล่นซ้ำ: ไฟล์นี้"},
        {L"media.repeat.next",  L"เล่นซ้ำ: เล่นวิดีโอหรือเสียงถัดไปต่อ"},
        {L"media.autoplay",     L"เล่นอัตโนมัติ"},
        {L"media.speed",        L"ความเร็วในการเล่น"},
        {L"media.volume",       L"ระดับเสียง"},
        {L"dlg.bookshelfclear", L"ลบรายการชั้นหนังสือทั้งหมด?"},
        {L"dlg.shelfdelete", L"ลบชั้นหนังสือนี้หรือไม่? (ไฟล์จะไม่ถูกลบ)"},
        {L"dlg.historyclear",   L"ล้างประวัติทั้งหมด?"},
        {L"group.today",        L"วันนี้"},
        {L"group.yesterday",    L"เมื่อวาน"},
        {L"group.thisweek",     L"สัปดาห์นี้"},
        {L"group.lastweek",     L"สัปดาห์ที่แล้ว"},
        {L"group.older",        L"ก่อนหน้า"},
        // กล่องโต้ตอบการตั้งค่า
        {L"settings.tab.general",   L"ทั่วไป"},
        {L"settings.tab.shortcuts", L"แป้นพิมพ์ลัด"},
        {L"settings.nav",           L"การนำทาง"},
        {L"settings.wrap",          L"วนซ้ำที่ปลาย"},
        {L"settings.spreadfirst",   L"หน้าแรกเดี่ยวในโหมดคู่"},
        {L"settings.spreadfirst.note", L"ในมุมมองสองหน้า จะแสดงเฉพาะหน้าแรก (ปก) เพียงหน้าเดียว"},
        {L"settings.reversepage",   L"ให้ด้านขวาเป็นหน้าถัดไป (ปุ่มเปลี่ยนหน้าและการคลิกซ้าย/ขวาบนหน้าจอ)"},
        {L"settings.clickzones",    L"ควบคุมด้วยการคลิกบนภาพ"},
        {L"settings.zonemore", L"เพิ่มพื้นที่ (รอบขอบ 20 จุด)"},
        {L"settings.gesture",      L"ใช้ท่าทางเมาส์"},
        {L"settings.gesturetrail", L"แสดงเส้นทางท่าทาง"},
        {L"settings.gesturecolor", L"สีเส้นทาง"},
        {L"settings.gesturecolor.orange", L"ส้ม"},
        {L"settings.gesturecolor.green", L"เขียว"},
        {L"settings.gesturecolor.cyan", L"ฟ้า"},
        {L"settings.gesturecolor.red", L"แดง"},
        {L"settings.gesturecolor.yellow", L"เหลือง"},
        {L"settings.gesturecolor.system", L"สีเน้นของ Windows"},
        {L"settings.viewermenu", L"แสดงเมนูคลิกขวาในแผงขวา (ตัวแสดงภาพและรายการ)"},
        {L"settings.gesturebutton", L"ปุ่มสำหรับท่าทาง"},
        {L"settings.gesturebutton.right", L"ปุ่มขวา"},
        {L"settings.gesturebutton.left", L"ปุ่มซ้าย (เฉพาะตัวแสดงภาพ)"},
        {L"settings.gesturebutton.both", L"ขวาและซ้าย (ซ้ายเฉพาะตัวแสดงภาพ)"},
        {L"settings.tab.gesture", L"ท่าทางเมาส์"},
        {L"settings.tab.click", L"การคลิกหน้าจอ"},
        {L"settings.zone.none", L"ไม่มี"},
        {L"settings.zone.help", L"ภาพถูกแบ่งเป็นหลายพื้นที่ เลือกการทำงานของคลิกซ้ายได้สำหรับแต่ละพื้นที่ที่ไม่ใช่ตรงกลาง ตรงกลางดับเบิลคลิกเพื่อสลับเต็มหน้าจอ และลากเพื่อเลื่อนภาพ"},
        {L"settings.zone.edge", L"ขนาดพื้นที่คลิก (%) ค่ายิ่งน้อย พื้นที่ซ้าย/ขวาและบน/ล่างจะยิ่งแคบ และตรงกลางที่ไม่ทำอะไรจะยิ่งกว้าง"},
        {L"settings.zone.prevbook", L"ไฟล์บีบอัด / โฟลเดอร์ก่อนหน้า"},
        {L"settings.zone.nextbook", L"ไฟล์บีบอัด / โฟลเดอร์ถัดไป"},
        {L"settings.gesture.add", L"เพิ่ม"},
        {L"settings.gesture.edit", L"แก้ไข"},
        {L"settings.gesture.remove", L"ลบ"},
        {L"settings.gesture.reset", L"รีเซ็ตท่าทาง"},
        {L"settings.gesture.draw", L"วาดที่นี่โดยกดปุ่มเมาส์ค้างแล้วลาก"},
        {L"settings.gesture.clear", L"ล้าง"},
        {L"settings.gesture.title", L"แก้ไขท่าทาง"},
        {L"settings.gesture.limit", L"สูงสุด 4 เส้น วาดทิศทางเดียวกันติดกันไม่ได้"},
        {L"settings.fileload",      L"โหลดไฟล์"},
        {L"settings.recursive",     L"แสดงภาพจากโฟลเดอร์ย่อย"},
        {L"settings.recursive.note", L"เมื่อเปิดโฟลเดอร์ ภาพในโฟลเดอร์ย่อยจะถูกแสดงในรายการด้วย"},
        {L"settings.media",         L"สื่อ"},
        {L"settings.autoplay",      L"เล่นอัตโนมัติ"},
        {L"settings.perf",          L"ประสิทธิภาพ"},
        {L"settings.memsection",    L"หน่วยความจำ"},
        {L"settings.cache",         L"จำกัดแคช"},
        {L"settings.cache.note", L"ขีดจำกัดหน่วยความจำสำหรับเก็บภาพที่โหลดไว้ล่วงหน้า ยิ่งมาก ย้อนกลับไปหน้าก่อนหน้าได้เร็วขึ้น"},
        {L"settings.thumbdisksection", L"การบันทึกภาพย่อ"},
        {L"settings.thumbdisk",     L"บันทึกปกไฟล์บีบอัดและโฟลเดอร์ลงดิสก์ (ครั้งต่อไปจะแสดงเร็วขึ้น)"},
        {L"settings.thumbdiskmb",   L"ขีดจำกัด (MB)"},
        {L"settings.thumbdiskused", L"ใช้ไป: %s"},
        {L"settings.thumbdiskclear",L"ลบภาพย่อที่บันทึกไว้"},
        {L"settings.thumbdisknote",  L"เมื่อเกินขีดจำกัด จะลบรายการที่ไม่ได้ใช้นานที่สุดโดยอัตโนมัติ"},
        {L"settings.thumbdiskclearconfirm", L"ลบภาพย่อที่บันทึกไว้ทั้งหมด (%s) หรือไม่?\n\nรูปภาพและไฟล์บีบอัดต้นฉบับจะไม่ถูกลบ\nภาพย่อจะถูกสร้างใหม่เมื่อแสดงครั้งถัดไป (ครั้งนั้นจะใช้เวลานานขึ้นเล็กน้อย)"},
        {L"settings.display",       L"การแสดงผล"},
        {L"settings.uisection", L"ส่วนติดต่อผู้ใช้"},
        {L"settings.enlarge",       L"ขยายภาพเล็กเมื่อปรับให้พอดีหน้าต่าง"},
        {L"settings.archivelist",   L"แสดงภาพย่อเมื่อเปิดไฟล์บีบอัด"},
        {L"settings.keepzoom",      L"คงการซูมเมื่อเปลี่ยนหน้า (หน้าถัดไปแสดงจากจุดเริ่มอ่าน)"},
        {L"settings.keeprotation",  L"คงการหมุนภาพภายในหนังสือหรือโฟลเดอร์เดียวกัน"},
        {L"settings.theme", L"ธีม"},
        {L"settings.theme.light", L"สว่าง"},
        {L"settings.theme.dark", L"มืด"},
        {L"settings.checkupdate", L"ตรวจหาการอัปเดตเมื่อเริ่มต้น"},
        {L"settings.language", L"ภาษา"},
        {L"settings.updates", L"การอัปเดต"},
        {L"notice.openfail", L"ไม่สามารถเปิดเบราว์เซอร์ได้ โปรดเปิดหน้านี้:"},
        {L"notice.copyurl", L"คัดลอก URL"},
        {L"settings.threshold",     L"แนวตั้งถึง (กว้าง/สูง)"},
        {L"settings.threshold.note", L"ในโหมดอัตโนมัติ หน้าที่ กว้าง ÷ สูง ไม่เกินค่านี้จะถือเป็นแนวตั้ง และแสดงเคียงกันสองหน้า"},
        {L"settings.thumbsize",     L"ขนาดภาพขนาดย่อ"},
        {L"settings.thumbsize.note", L"ขนาดของภาพในมุมมองตาราง (รายการภาพย่อ)"},
        {L"settings.previewsize",   L"ขนาดตัวอย่าง"},
        {L"settings.previewsize.note", L"เมื่อเปิดตัวอย่างในแถบนำทาง นี่คือขนาดของตัวอย่างที่แสดงเมื่อวางเคอร์เซอร์บนภาพหรือไฟล์บีบอัดในทรีหรือรายการ"},
        {L"settings.fontsize",      L"ขนาดตัวอักษร"},
        {L"settings.fontsize.note", L"ขนาดตัวอักษรด้านซ้ายและด้านล่าง เช่น ทรี รายการไฟล์ ประวัติ แถบสถานะ"},
        {L"settings.navbarscale",      L"ขนาดปุ่มแถบนำทาง (%)"},
        {L"settings.navbarscale.note", L"ขนาดของปุ่มในแถวบนสุด (ย้อนกลับ ไปข้างหน้า ชั้นหนังสือ การตั้งค่า ฯลฯ) ตั้งได้ 50 ถึง 100 โดย 100 คือขนาดเดิม"},
        {L"settings.showaddress",   L"แสดงแถบที่อยู่"},
        {L"settings.showstatus",    L"แสดงแถบสถานะ"},
        {L"settings.autohidetoolbar", L"แสดงแถบเครื่องมือของตัวแสดงภาพเฉพาะเมื่อชี้เคอร์เซอร์"},
        {L"settings.detachedtoolbar", L"แสดงแถบเครื่องมือตลอดเวลาในหน้าต่างที่แยกออกมา"},
        {L"settings.hidefilelist", L"ซ่อนเฉพาะรายการไฟล์ (ขยายแผนผัง)"},
        {L"settings.simplehidesidenav", L"ในโหมดเรียบง่าย เมื่อซ่อนแถบด้านข้าง ให้ซ่อนแถวปุ่มเล็กด้านบนด้วย"},
        {L"settings.simplehidesidenav.note", L"เลื่อนเคอร์เซอร์ไปที่ขอบบนสุดของหน้าต่างเพื่อแสดงแถวปุ่มบนภาพ"},
        {L"settings.pagegauge",       L"แสดงแถบหน้าเมื่อเลื่อนเคอร์เซอร์ไปที่ด้านล่างของตัวแสดงภาพ"},
        {L"settings.pagegaugealways", L"แสดงแถบหน้าตลอดเวลา (ไม่บังภาพ)"},
        {L"settings.hidecursor",      L"ซ่อนเคอร์เซอร์เมื่อไม่ขยับเมาส์บนภาพ"},
        {L"settings.aisection", L"AI"},
        {L"settings.aiupscale", L"ปรับภาพที่ขยายให้คมชัดด้วย AI"},
        {L"settings.aiupscale.note", L"“waifu2x” ซึ่งเป็น AI ขยายภาพสำหรับมังงะและภาพวาด จะวาดภาพใหม่ให้ใหญ่ขึ้น 2 เท่า ทำให้เส้นและตัวอักษรคมชัด และลบสัญญาณรบกวนของ JPEG ทำงานบน GPU ของพีซีเครื่องนี้และไม่ส่งภาพออกไปภายนอก ไฟล์ต้นฉบับไม่เปลี่ยนแปลง มีผลเฉพาะภาพที่แสดงใหญ่กว่าขนาดจริง"},
        {L"status.ainotavailable", L"พีซีเครื่องนี้ใช้การปรับภาพด้วย AI ไม่ได้"},
        {L"settings.starrating", L"ใช้การให้คะแนนดาว (1–5)"},
        {L"settings.starrating.note", L"เมื่อเปิด คลิกดาวบนแถบเครื่องมือเพื่อให้คะแนนหนังสือและภาพ 1 ถึง 5 ดาว รายการที่ให้คะแนนแล้วจะจัดกลุ่มตามจำนวนดาวในหน้าจอ ★"},
        {L"settings.action",        L"การดำเนินการ"},
        {L"settings.key",           L"ปุ่ม"},
        {L"settings.addkey",        L"เพิ่มปุ่ม..."},
        {L"settings.removekey",     L"ลบปุ่ม"},
        {L"settings.resetkeys",     L"รีเซ็ตปุ่มลัด"},
        {L"settings.resetall",      L"รีเซ็ตทั้งหมด"},
        {L"settings.ok",            L"ตกลง"},
        {L"settings.cancel",        L"ยกเลิก"},
        {L"settings.resetconfirm",  L"รีเซ็ตการตั้งค่าทั้งหมด?"},
        {L"settings.keycapture",    L"ป้อนปุ่ม"},
        {L"settings.keyprompt",     L"กดปุ่มคีย์ ปุ่มเมาส์ หรือหมุนล้อเลื่อน\n\nดับเบิลคลิก และ Ctrl / Shift / Alt + คลิกซ้าย/ขวา\nให้ทำภายในหน้าต่างนี้"},
        {L"input.left", L"คลิกซ้าย"},
        {L"input.right", L"คลิกขวา"},
        {L"input.middle", L"ปุ่มกลาง"},
        {L"input.x1", L"ปุ่มย้อนกลับ"},
        {L"input.x2", L"ปุ่มไปข้างหน้า"},
        {L"input.wheel_up", L"ล้อเลื่อนขึ้น"},
        {L"input.wheel_down", L"ล้อเลื่อนลง"},
        {L"input.tilt_left", L"เอียงล้อซ้าย"},
        {L"input.tilt_right", L"เอียงล้อขวา"},
        {L"input.mid_wheel_up", L"ปุ่มกลาง+ล้อเลื่อนขึ้น"},
        {L"input.mid_wheel_down", L"ปุ่มกลาง+ล้อเลื่อนลง"},
        {L"input.dblclick", L"ดับเบิลคลิก"},
        {L"input.gesture", L"ท่าทาง"},
        {L"gesture.none", L"(ไม่มี)"},
        {L"settings.keyprompt.gesture", L"ลากด้วยปุ่มขวาเพื่อกำหนดท่าทางเมาส์"},
        {L"kb.zoom_in_smooth", L"ขยายแบบนุ่มนวล"},
        {L"kb.zoom_out_smooth", L"ย่อแบบนุ่มนวล"},
        {L"settings.keyconflict", L"อินพุตนี้ถูกกำหนดให้การทำงานด้านบนแล้ว ต้องการกำหนดใหม่หรือไม่?"},
        // กล่องโต้ตอบช่วยเหลือ
        {L"help.title",         L"ช่วยเหลือ - วิธีใช้ karikari"},
        {L"help.tab.basic",     L"พื้นฐาน"},
        {L"help.tab.view",      L"โหมดมุมมอง"},
        {L"help.tab.tree",      L"มุมมองต้นไม้"},
        {L"help.tab.file",      L"จัดการไฟล์"},
        {L"help.tab.settings",  L"ตั้งค่า"},
        {L"help.tab.about",     L"เกี่ยวกับ"},
        {L"help.version",       L"เวอร์ชัน 1.0.0"},
        {L"help.subtitle",      L"โปรแกรมดูภาพ วิดีโอ และไฟล์บีบอัด"},
        {L"help.authorlabel",   L"ผู้พัฒนา:"},
        {L"help.authorname",    L"shimao"},
        {L"help.desclabel",     L"คำอธิบาย:"},
        {L"help.desc1",         L"เรียกดูไฟล์ ZIP/RAR/7z โดยตรง รองรับมุมมองคู่หน้าและเล่นวิดีโอ"},
        {L"help.desc2",         L""},
        {L"help.close",         L"ปิด"},
        {L"help.checkupdate",    L"ตรวจสอบอัปเดต"},
        {L"help.update.checking", L"กำลังตรวจสอบ..."},
        {L"help.update.latest",  L"คุณใช้เวอร์ชันล่าสุดแล้ว"},
        {L"help.update.available", L"v%s พร้อมใช้งาน"},
        {L"update.popup", L"มีเวอร์ชันใหม่ %s\nเปิดหน้าดาวน์โหลดหรือไม่?"},
        {L"help.update.error",   L"ไม่สามารถตรวจสอบได้"},
        {L"help.update.download", L"ดาวน์โหลด"},
        {L"help.text.basic",
            L"■ ดูภาพ\r\n"
            L"  ・เลือกโฟลเดอร์หรือไฟล์บีบอัดจากต้นไม้หรือรายการไฟล์ทางซ้าย\r\n"
            L"  ・ใช้ปุ่ม ← → หรือล้อเลื่อนเมาส์เพื่อเปลี่ยนหน้า\r\n"
            L"  ・กด Home / End เพื่อไปหน้าแรกหรือหน้าสุดท้าย\r\n"
            L"  ・“{settings.clickzones}” เปิดอยู่ตั้งแต่แรก (สลับด้วยปุ่มรูปเคอร์เซอร์บนแถบเครื่องมือของตัวแสดงภาพ) ภาพถูกแบ่งเป็น 13 พื้นที่ แต่ละพื้นที่มีการทำงานของตัวเอง\r\n"
            L"  ・เปิด “{settings.zonemore}” ในแท็บ “{settings.tab.click}” เพื่อแบ่งแถวบนและล่างเป็น 7 และคอลัมน์ซ้ายขวาเป็น บน / กลาง / ล่าง รวม 20 พื้นที่รอบขอบ (พื้นที่ที่เพิ่มจะเริ่มเป็น “{settings.zone.none}”) พื้นที่ที่เพิ่มซึ่งตั้งเป็น “{settings.zone.none}” จะรวมเข้ากับปุ่มกลางที่อยู่ติดกัน\r\n"
            L"  ・“ขนาดพื้นที่คลิก” ในแท็บ “{settings.tab.click}” จะทำให้พื้นที่ซ้าย/ขวาและบน/ล่างแคบลงพร้อมกัน (5 ถึง 25% ค่าเริ่มต้นคือ 19 รูปข้าง ๆ แสดงขนาด)\r\n"
            L"  ・ค่าเริ่มต้น: ซ้าย/ขวาเปลี่ยนหน้า (ซ้ายคือหน้าถัดไป) มุมซ้ายบน/ขวาบนไปหน้าสุดท้าย/หน้าแรก กึ่งกลางบน/ล่างไปไฟล์บีบอัดหรือโฟลเดอร์ก่อนหน้า/ถัดไป พื้นที่ด้านในของแถวบนคือ “{kb.image_only}” และไปโฟลเดอร์แม่ แถวล่างเปิดชั้นหนังสือ ประวัติ รายการภาพย่อ และดาว\r\n"
            L"  ・เมื่อเปิด “{settings.reversepage}” ซ้ายและขวาของการเปลี่ยนหน้าและหน้าแรก/หน้าสุดท้ายจะสลับกัน\r\n"
            L"  ・เปลี่ยนการทำงานของแต่ละพื้นที่ที่ไม่ใช่ตรงกลางได้ที่แท็บ “{settings.tab.click}” ในการตั้งค่า (ดับเบิลคลิกตรงกลางเพื่อสลับเต็มหน้าจอ)\r\n"
            L"  ・ปุ่มในวิธีใช้นี้เป็นค่าเริ่มต้น เปลี่ยนได้ที่ \"{settings.tab.shortcuts}\" ในการตั้งค่า\r\n"
            L"\r\n"
            L"■ เปิดไฟล์บีบอัด\r\n"
            L"  ・รองรับไฟล์ ZIP, 7z, RAR, TAR (รวม tar.gz ฯลฯ), CBZ, CBR, CB7, CBT และ LZH\r\n"
            L"  ・เปิด PDF และ EPUB แบบภาพเป็นหนังสือได้เหมือนไฟล์บีบอัด\r\n"
            L"  ・เมื่อเปิดไฟล์บีบอัด กด ↑ ↓ เพื่อไปยังไฟล์บีบอัดก่อนหน้าหรือถัดไปในโฟลเดอร์เดียวกัน\r\n"
            L"  ・เมื่อดูโฟลเดอร์แบบเต็มจอ กด ↑ ↓ เพื่อไปยังโฟลเดอร์ก่อนหน้าหรือถัดไป\r\n"
            L"\r\n"
            L"■ เล่นวิดีโอและเสียง\r\n"
            L"  ・กด Space เพื่อสลับเล่น/หยุดชั่วคราว\r\n"
            L"  ・กดปุ่ม \"A\" บนแถบเล่นเพื่อเปิด/ปิดเล่นอัตโนมัติ\r\n"
            L"  ・ปุ่มเล่นซ้ำบนแถบเล่นจะสลับระหว่างปิด เล่นไฟล์นี้ซ้ำ และเล่นวิดีโอหรือเสียงถัดไปในโฟลเดอร์หรือไฟล์บีบอัดเดียวกัน หากเปิด “{settings.wrap}” เมื่อจบไฟล์สุดท้ายจะกลับไปไฟล์แรก\r\n"
            L"\r\n"
            L"■ ภาพย่อในไฟล์บีบอัด\r\n"
            L"  ・เมื่อเปิดไฟล์บีบอัด ภาพข้างในจะแสดงเป็นภาพย่อทางขวาก่อน คลิกภาพเพื่อแสดงหน้านั้น\r\n"
            L"  ・ขณะดูหน้า กด \"{kb.nav_up}\" (Alt+↑) เพื่อกลับไปที่รายการภาพย่อ\r\n"
            L"  ・หมุนล้อขณะกดล้อค้างไว้ หรือใช้ Ctrl+ล้อ เพื่อเปลี่ยนขนาดภาพย่อ\r\n"
            L"  ・ปุ่มบนแถบเครื่องมือของตัวแสดงภาพใช้สลับ \"{settings.archivelist}\"\r\n"
            L"\r\n"
            L"■ ท่าทางเมาส์\r\n"
            L"  ・บนตัวแสดงภาพและรายการภาพย่อทางขวา กดปุ่มขวาค้างไว้ ลาก แล้วปล่อย\r\n"
            L"  ・← {kb.nav_back}　→ {kb.nav_forward}　↑ {kb.prev_archive}　↓ {kb.next_archive}　↑↓ {kb.nav_up}　↓← {kb.last_page}　↓→ {kb.first_page}\r\n"
            L"  ・กด Esc หรือคลิกซ้ายระหว่างวาดเพื่อยกเลิก\r\n"
            L"  ・ในแท็บ \"{settings.tab.gesture}\" ของการตั้งค่า เปลี่ยนท่าทางหรือให้วาดด้วยปุ่มซ้ายได้ด้วย\r\n"},
        {L"help.text.view",
            L"■ มุมมองสองหน้า\r\n"
            L"  ・ในโหมดอัตโนมัติ ภาพแนวตั้งแสดงเป็นสองหน้า ภาพแนวนอนแสดงเดี่ยว\r\n"
            L"  ・กด 1 สำหรับเดี่ยว, 2 สำหรับคู่, 3 สำหรับอัตโนมัติ\r\n"
            L"  ・{kb.binding} (B): {kb.bind_ltr} / {kb.bind_rtl}\r\n"
            L"\r\n"
            L"■ ซูม (ขยาย / ย่อ)\r\n"
            L"  ・กด Ctrl ค้างแล้วเลื่อนล้อเมาส์เพื่อซูมอย่างราบรื่น\r\n"
            L"  ・หมุนล้อเมาส์ขณะกดล้อค้างไว้ก็ซูมอย่างราบรื่นได้เช่นกัน\r\n"
            L"  ・กด Ctrl+0 เพื่อรีเซ็ตซูมเป็น 100% หากต้องการขนาดจริง ใช้ \"{kb.original}\"\r\n"
            L"  ・ปุ่มรูปกุญแจข้างระดับการซูมใช้สลับ \"{settings.keepzoom}\" (คลิกขวาที่ระดับการซูมก็ได้เช่นกัน)\r\n"
            L"\r\n"
            L"■ หมุน\r\n"
            L"  ・หมุนภาพด้วยปุ่มแถบเครื่องมือหรือ Ctrl+R\r\n"
            L"  ・การหมุนจะคงอยู่เมื่อเปลี่ยนหน้าภายในหนังสือหรือโฟลเดอร์เดียวกัน (ปิดได้ที่ “{settings.keeprotation}” ในการตั้งค่า) ขณะแสดงสองหน้าจะหมุนไม่ได้\r\n"
            L"\r\n"
            L"■ เต็มจอ\r\n"
            L"  ・กด F11 เพื่อสลับเต็มจอ\r\n"
            L"  ・กด Esc เพื่อกลับสู่มุมมองปกติ\r\n"
            L"  ・{menu.simple_mode} (X): ซ่อนแถบต่างๆ เหลือเฉพาะแถบด้านข้าง\r\n"
            L"  ・ปุ่มทางขวาของแถบนำทางที่เป็นรูปหน้าต่างมีช่องด้านล่าง จะซ่อนเฉพาะรายการไฟล์และขยายแผนผังลงไปจนสุด กดอีกครั้งเพื่อแสดงกลับ ระหว่างซ่อนยังพลิกหน้าได้ตามปกติ\r\n"
            L"  ・ปุ่มถัดไปที่เป็นรูปหน้าต่างมีช่องด้านบน จะซ่อนเฉพาะแถบเครื่องมือตัวแสดงภาพ กดอีกครั้งเพื่อแสดงกลับ\r\n"
            L"  ・ดับเบิลคลิกก็สลับเต็มหน้าจอได้เช่นกัน (ในพื้นที่ที่กำหนดการทำงานไว้จะทำงานนั้นแทน ค่าเริ่มต้นสลับเต็มหน้าจอได้เฉพาะตรงกลาง)\r\n"
            L"\r\n"
            L"■ แถบต่างๆ\r\n"
            L"  ・ใน \"{settings.display}\" ของการตั้งค่า ซ่อนแถบที่อยู่และแถบสถานะได้\r\n"
            L"  ・แถบที่อยู่ (ที่พิมพ์เส้นทางเพื่อไปยังที่นั่นได้) จะซ่อนอยู่ในตอนแรก เปิด “{settings.showaddress}” เพื่อแสดง\r\n"
            L"  ・เปิด \"{settings.autohidetoolbar}\" ที่เดียวกัน แถบเครื่องมือจะแสดงเฉพาะเมื่อชี้เคอร์เซอร์ที่บนสุดของบานขวา และภาพจะเต็มบานขวา\r\n"
            L"\r\n"
            L"■ แถบหน้า\r\n"
            L"  ・เลื่อนเคอร์เซอร์ไปที่ด้านล่างของตัวแสดงภาพเพื่อแสดงแถบหน้า คลิกหรือลากเพื่อไปยังหน้านั้น พร้อมภาพย่อและหมายเลขหน้า\r\n"
            L"  ・ปิดได้ด้วย “{settings.pagegauge}” ในแท็บ “{settings.display}” ของการตั้งค่า\r\n"
            L"  ・เปิด “{settings.pagegaugealways}” เพื่อให้มีแถบบาง ๆ พร้อมหมายเลขหน้าอยู่ใต้ภาพตลอดเวลา ภาพจะแสดงพอดีเหนือแถบจึงไม่ทับกัน แถบจะไม่แสดงเมื่อเล่นวิดีโอหรือมีภาพเพียงภาพเดียว\r\n"
            L"\r\n"
            L"■ การซ่อนเคอร์เซอร์\r\n"
            L"  ・หากไม่ขยับเมาส์บนภาพ 3 วินาที เคอร์เซอร์และป้ายบอกพื้นที่คลิกจะหายไป และจะกลับมาเมื่อขยับเมาส์ ระหว่างที่ซ่อนอยู่ยังคลิกและใช้ล้อเมาส์ได้ตามปกติ\r\n"
            L"  ・ปิดได้ด้วย “{settings.hidecursor}” ในแท็บ “{settings.display}” ของการตั้งค่า\r\n"
            L"\r\n"
            L"■ การสัมผัส\r\n"
            L"  ・จีบนิ้วเพื่อซูม ปัดไปด้านข้างเพื่อไปหน้าก่อน/ถัดไป และลากเพื่อเลื่อนภาพที่ขยายอยู่\r\n"
            L"\r\n"
            L"■ เปลี่ยนหน้าอัตโนมัติ\r\n"
            L"  ・เริ่มหรือหยุดด้วยปุ่มเล่นบนแถบเครื่องมือของตัวแสดงภาพหรือปุ่ม A คลิกขวาที่ปุ่มเพื่อเลือกช่วงเวลา (1 ถึง 60 วินาที)\r\n"
            L"  ・เปิด “สุ่ม” ในเมนูเพื่อแสดงหน้าแบบสุ่มจากโฟลเดอร์หรือไฟล์บีบอัดปัจจุบันทุกครั้ง (อาจซ้ำกันและไม่หยุด) เมื่อเปลี่ยนหน้าด้วยมือจะเป็นลำดับปกติ\r\n"
            L"  ・ถ้าเปลี่ยนหน้าเองจะยังทำงานต่อและเริ่มนับเวลาใหม่ เมื่อถึงท้ายเล่มจะทำตาม “{settings.wrap}” (ถ้าปิดจะหยุด)\r\n"
            L"  ・จะรอในหน้าวิดีโอ เสียง และขณะแสดงรายการภาพย่อ\r\n"
            L"\r\n"
            L"■ {corr.title}\r\n"
            L"  ・กด E หรือกด “{settings.correction.open}” ที่ “{corr.title}” ในแท็บ “{settings.display}” ของการตั้งค่า เพื่อเปิดหน้าต่าง เปลี่ยนหน้าได้ขณะที่เปิดอยู่ และเห็นผลทันที ไฟล์ต้นฉบับจะไม่ถูกแก้ไข\r\n"
            L"  ・เลือก “{corr.preset}” ที่ใกล้เคียง แล้วปรับด้วยแถบเลื่อน คลิกขวาที่แถบเลื่อนเพื่อคืนค่าเริ่มต้นของรายการนั้น “{corr.save}” ใช้เก็บค่าของคุณเอง\r\n"
            L"  ・กด Shift+E เพื่อเปิดหรือปิด เมื่อเลือก “{corr.own}” ค่าของหนังสือเล่มนั้นจะถูกจำแยกไว้\r\n"
            L"  ・ปุ่มบนแถบเครื่องมือจะซ่อนไว้ในตอนแรก (แสดงได้โดยแก้ไขแถบเครื่องมือ) ไม่มีผลกับวิดีโอและภาพขนาดย่อ\r\n"
            L"\r\n"
            L"■ {settings.aiupscale}\r\n"
            L"  ・AI ที่ใช้คือ “waifu2x” ซึ่งเรียนรู้จากภาพวาดจำนวนมาก จะวาดภาพใหม่ให้กว้างและสูงขึ้น 2 เท่า ทำให้เส้นและตัวอักษรที่เบลอคมชัด และลบสัญญาณรบกวนของ JPEG เหมาะสำหรับมังงะและภาพวาด ส่วนภาพถ่ายอาจสูญเสียพื้นผิวละเอียด\r\n"
            L"  ・มีผลเฉพาะภาพที่แสดงใหญ่กว่าขนาดจริง สำหรับภาพเล็ก ให้เปิด “{settings.enlarge}” หรือซูมเข้า ภาพที่ใหญ่กว่าหน้าจอจะแสดงแบบย่อ จึงไม่เปลี่ยนแปลง\r\n"
            L"  ・ภาพปกติจะแสดงก่อน แล้วเปลี่ยนเป็นภาพใหม่เมื่อเสร็จ ทำงานบน GPU ของพีซีเครื่องนี้ ไม่ส่งข้อมูลผ่านอินเทอร์เน็ต ต้องใช้ GPU ที่รองรับ Vulkan ไฟล์ต้นฉบับไม่เปลี่ยนแปลง\r\n"
            L"  ・ไม่มีผลกับ PDF วิดีโอ ภาพเคลื่อนไหว ภาพที่มีส่วนโปร่งใส และภาพที่เกินประมาณ 4.2 ล้านพิกเซล กำหนดปุ่มในแท็บ “{settings.tab.shortcuts}” ของการตั้งค่าเพื่อเปรียบเทียบตอนเปิดและปิด\r\n"
            L"\r\n"
            L"■ แยก / นำกลับตัวแสดงภาพ\r\n"
            L"  ・ปุ่มด้านขวาสุดของแถบเครื่องมือตัวแสดงภาพจะแยกตัวแสดงภาพออกเป็นหน้าต่างของตัวเอง ปิดหน้าต่างนั้นเพื่อนำกลับ ในหน้าต่างนั้น แถบเครื่องมือจะแสดงเมื่อเลื่อนเคอร์เซอร์ไปด้านบนสุดเท่านั้น เปิด “{settings.detachedtoolbar}” ในแท็บ “{settings.display}” ของการตั้งค่าเพื่อให้แสดงตลอดเวลา (ยกเว้นวิดีโอและโหมดเต็มหน้าจอ)\r\n"},
        {L"help.text.tree",
            L"■ สี่โหมด\r\n"
            L"  ・โหมดปกติ: แสดงรายการโปรด, โฟลเดอร์ที่ใช้บ่อย และไดรฟ์\r\n"
            L"  ・โหมดชั้นหนังสือ: แสดงเฉพาะไฟล์บีบอัดและโฟลเดอร์ที่คุณลงทะเบียน\r\n"
            L"    สามารถสร้างชั้นหนังสือเพื่อจัดระเบียบได้\r\n"
            L"  ・โหมดประวัติ: แสดงไฟล์บีบอัด วิดีโอ และเสียงที่เคยเปิด ล่าสุดก่อน\r\n"
            L"  ・โหมด ★: แสดงรายการที่ให้คะแนนแล้ว จัดกลุ่มตามจำนวนดาว\r\n"
            L"  ・ในโหมดเรียบง่าย ปุ่มเล็กเหนือแผนผังโฟลเดอร์ใช้สลับโหมด เปิดการตั้งค่า และแสดงแถบเครื่องมือตัวแสดงได้\r\n"
            L"  ・ในโหมดเรียบง่ายเมื่อซ่อนแถบด้านข้าง สามารถซ่อนแถวปุ่มเล็กได้ด้วย (การตั้งค่า) เลื่อนเคอร์เซอร์ไปที่ขอบบนของหน้าต่างเพื่อแสดง\r\n"
            L"  ・⤒ {ui.treetop}　○ {ui.treereveal}　⤓ {ui.treebottom}\r\n"
            L"\r\n"
            L"■ รายการโปรด\r\n"
            L"  ・คลิกขวาที่โฟลเดอร์หรือไฟล์บีบอัดแล้วเลือก \"{ctx.addfav}\"\r\n"
            L"  ・หากต้องการเอาออก คลิกขวาแล้วเลือก \"{ctx.removefav}\" (ไฟล์ไม่ถูกลบ)\r\n"
            L"\r\n"
            L"■ ชั้นหนังสือ\r\n"
            L"  ・คลิกขวาแล้วเลือก \"{ctx.addshelf}\" เพื่อเพิ่มลงในชั้นที่เลือก\r\n"
            L"  ・คลิกขวาที่โฟลเดอร์แล้วเลือก \"{ctx.shelfascat}\" เพื่อเพิ่ม\r\n"
            L"    โฟลเดอร์ ไฟล์บีบอัด และภาพภายในพร้อมกัน\r\n"
            L"  ・ชั้นที่สร้างแบบนี้จะตามโฟลเดอร์ต้นทาง: เมื่อเนื้อหาเปลี่ยน ชั้นจะอัปเดตเมื่อแสดงครั้งถัดไป\r\n"
            L"\r\n"
            L"■ การให้คะแนนดาว (1–5)\r\n"
            L"  ・ชี้ที่ดาวห้าดวงบนแถบเครื่องมือตัวแสดงแล้วคลิกเพื่อให้คะแนนหนังสือหรือภาพที่กำลังดู คลิกจำนวนเดิมอีกครั้งเพื่อล้าง (ใช้ Ctrl+1 ถึง 5 หรือคลิกขวา “{ctx.rate}” ได้เช่นกัน)\r\n"
            L"  ・ปุ่ม ★ บนแถบนำทางจะแสดงหน้าจอ ★ ในรูปแบบเดียวกับชั้นหนังสือ โดยมีหนึ่งชั้นต่อจำนวนดาว คลิกรายการเพื่อเปิดที่ตำแหน่งเดิม สำหรับไฟล์บีบอัดหรือ PDF จะให้คะแนนทั้งไฟล์\r\n"
            L"  ・ปิดได้ที่ “{settings.starrating}” ในแท็บ “{settings.display}” ของการตั้งค่า คะแนนที่ให้ไว้จะยังคงอยู่\r\n"
            L"\r\n"
            L"■ NAS และพีซีเครื่องอื่น (เครือข่าย)\r\n"
            L"  ・เปิด “{tree.network}” ใต้ไดรฟ์ในแผนผัง เพื่อแสดง NAS และพีซีในเครือข่ายของคุณ (อาจใช้เวลาประมาณ 30 วินาทีจึงจะพบทั้งหมด)\r\n"
            L"  ・หากไม่พบเครื่องของคุณ ให้คลิก “{net.add}” แล้วป้อนชื่อหรือที่อยู่ IP หากต้องการนำออก ให้คลิกขวาแล้วเลือก “{net.remove}”\r\n"
            L"  ・หากต้องใช้รหัสผ่าน Windows จะถาม รหัสผ่านจะไม่ถูกบันทึกในการตั้งค่าของ karikari\r\n"
            L"  ・หากขึ้นว่า “{net.offline}” ให้ยุบรายการแล้วเปิดใหม่เพื่อลองอีกครั้ง\r\n"
            L"\r\n"
            L"■ กรองแผนผังโฟลเดอร์\r\n"
            L"  ・พิมพ์ในช่องที่แถวหัวเรื่อง จะเหลือเฉพาะรายการที่ชื่อมีข้อความนั้น\r\n"
            L"  ・โหมดปกติ: ค้นหาในโฟลเดอร์ที่เปิดอยู่ (ไม่ค้นหาในโฟลเดอร์ที่ปิดอยู่)\r\n"
            L"  ・โหมดชั้นหนังสือ: ค้นหาในชั้นหนังสือทั้งหมดและหนังสือในชั้น\r\n"
            L"  ・รายการที่ตรงจะแสดงเป็นตัวหนา ลบข้อความในช่องเพื่อกลับเหมือนเดิม\r\n"
            L"  ・เมื่อสลับโหมด ช่องจะว่างเปล่า\r\n"},
        {L"help.text.file",
            L"■ รายการไฟล์\r\n"
            L"  ・ใช้ปุ่มด้านบนเพื่อสลับระหว่างมุมมองรายการและตาราง (ภาพย่อ)\r\n"
            L"  ・ในมุมมองตาราง ใช้ Ctrl+ลูกล้อ หรือกดลูกล้อค้างไว้แล้วหมุน เพื่อเปลี่ยนขนาดภาพย่อ\r\n"
            L"  ・{nav.hover} (P): แสดงเมื่อชี้เมาส์ที่ภาพหรือไฟล์บีบอัด\r\n"
            L"\r\n"
            L"■ เปลี่ยนชื่อ\r\n"
            L"  ・เลือกไฟล์หรือโฟลเดอร์แล้วกด F2 เพื่อแก้ไขชื่อ\r\n"
            L"\r\n"
            L"■ ลบไฟล์\r\n"
            L"  ・กด Delete หรือใช้เมนูคลิกขวาเพื่อลบ\r\n"
            L"  ・ไฟล์ที่ลบจะไปที่ถังขยะ ในที่ที่ไม่มีถังขยะ (เช่น เครือข่าย)\r\n"
            L"    จะถามก่อนลบถาวร\r\n"
            L"\r\n"
            L"■ กรองไฟล์\r\n"
            L"  ・พิมพ์ข้อความในช่องด้านบนรายการไฟล์\r\n"
            L"    เพื่อแสดงเฉพาะไฟล์ที่ตรงกัน\r\n"
            L"\r\n"
            L"■ ค้นในโฟลเดอร์ย่อย (กรองแบบลึก)\r\n"
            L"  ・กดปุ่มแว่นขยายทางขวาของช่องกรองของต้นไม้ (Ctrl+Shift+F) ช่องกรองจะค้นแบบลึก กดอีกครั้งเพื่อกลับ\r\n"
            L"  ・พิมพ์ส่วนหนึ่งของชื่อแล้วกด Enter จะไล่ดูทุกโฟลเดอร์ใต้โฟลเดอร์ที่เลือกในต้นไม้ (ไม่ค้นในไฟล์บีบอัด)\r\n"
            L"  ・ต้นไม้จะเหลือเพียงเส้นทางถึงโฟลเดอร์นั้น และโฟลเดอร์ ไฟล์บีบอัด รูปภาพ วิดีโอที่ชื่อตรง เป็นตัวหนา\r\n"
            L"  ・คลิกแถวเพื่อเปิดเหมือนต้นไม้ปกติ (รูปภาพจะเปิดโฟลเดอร์ของมันและแสดงรูป)\r\n"
            L"  ・คลิกขวาที่โฟลเดอร์แล้วเลือก “ค้นหาในโฟลเดอร์นี้…” เพื่อค้นจากที่นั่น\r\n"
            L"  ・คำที่คั่นด้วยช่องว่างต้องอยู่ในชื่อทั้งหมด Esc เพื่อหยุด ล้างช่องเพื่อคืนต้นไม้เดิม\r\n"},
        {L"help.text.settings",
            L"  ・ภาษาและธีม ({settings.theme.light} / {settings.theme.dark}) เปลี่ยนทันทีที่เลือก\r\n"
            L"    และบันทึกเมื่อกด \"{settings.ok}\"\r\n"
            L"  ・การตั้งค่าอื่นมีผลเมื่อกด \"{settings.ok}\"\r\n"
            L"\r\n"
            L"■ เปลี่ยนปุ่มลัด\r\n"
            L"  ・ปรับแต่งปุ่มทั้งหมดในแท็บ \"{settings.tab.shortcuts}\" ของการตั้งค่า\r\n"
            L"  ・สามารถกำหนดหลายปุ่มให้กับการดำเนินการเดียวได้\r\n"
            L"  ・กำหนดปุ่มเมาส์ ล้อเลื่อน F13-F24 และปุ่มมีเดียได้ด้วย\r\n"
            L"\r\n"
            L"■ เปลี่ยนท่าทางเมาส์\r\n"
            L"  ・เพิ่ม แก้ไข และลบท่าทางได้ในแท็บ \"{settings.tab.gesture}\" วาดเองหรือใช้ปุ่มลูกศร\r\n"
            L"  ・เลือกปุ่มที่ใช้ (ขวาหรือซ้าย) การแสดงเส้นทางและสีได้ด้วย\r\n"
            L"  ・เมนูคลิกขวาในแผงขวา (ตัวแสดงภาพและรายการ) ปิดไว้ตั้งแต่แรก เปิดได้ในแท็บนี้\r\n"
            L"\r\n"
            L"■ เลือกและจัดเรียงปุ่มบนแถบเครื่องมือ\r\n"
            L"  ・กด “{toolbar.edit}” ที่ “{settings.toolbarbuttons}” ในแท็บ “{settings.display}” การตั้งค่าจะถูกบันทึกและปิด แล้วเริ่มการแก้ไข\r\n"
            L"  ・ลากปุ่มเพื่อย้าย คลิกขวาที่แถบเครื่องมือเพื่อแสดงหรือซ่อนปุ่ม (“{toolbar.reset}” ก็อยู่ที่นั่น)\r\n"
            L"  ・เมื่อเสร็จแล้ว กด “{toolbar.done}” หรือปุ่ม Esc\r\n"},
    };
}

// 言語コードとロード関数のテーブル
struct LangEntry {
    const wchar_t* code;
    void (*loader)();
};

static const LangEntry g_langTable[] = {
    { L"ja",    LoadJa },
    { L"en",    LoadEn },
    { L"zh-CN", LoadZhCN },
    { L"zh-TW", LoadZhTW },
    { L"ko",    LoadKo },
    { L"es",    LoadEs },
    { L"pt-BR", LoadPtBR },
    { L"fr",    LoadFr },
    { L"de",    LoadDe },
    { L"ru",    LoadRu },
    { L"vi",    LoadVi },
    { L"th",    LoadTh },
};

static const std::wstring kEmpty;

void I18nInit(const std::wstring& lang) { I18nSetLang(lang); }

void I18nSetLang(const std::wstring& lang)
{
    g_lang = lang;
    for (const auto& entry : g_langTable)
    {
        if (lang == entry.code) { entry.loader(); return; }
    }
    LoadJa(); // デフォルト日本語
}

const std::wstring& I18nGet(const std::wstring& key)
{
    auto it = g_strings.find(key);
    if (it != g_strings.end()) return it->second;
    return kEmpty;
}

const std::wstring& I18nGetLang() { return g_lang; }
