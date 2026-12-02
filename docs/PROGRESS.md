# 開発進捗メモ

## 2026-12-02: スクロールバーが要らない時も、その場所の帯を残す（ファイル一覧・ツリー）
- ファイルが少なくスクロールバーが要らない時、その場所の灰色の帯ごと消え、フィルター欄・見出しの右端の四角と揃わなかった
- 一覧とツリーにサブクラス（`ThemeAttachScrollReserve`）を付け、縦のスクロールバーが出ていない時だけ右端にその幅を取り（非クライアント領域）、スクロールバーの地そのものをテーマで描く（四角の色で塗ると、ダークでは地の色 23 と四角の 32 が違い、出たり消えたりで色が変わるため）。中身の幅は有無で変わらないので、列の幅もがたつかない

## 2026-12-02: 正式版 1.3.0
- データ消失の修正、PDF 対応、ダークモード、先読みの改善などを配布する

## 2026-12-02: フィルター欄に「×」（ワンクリックで消す）
- ファイル一覧のフィルター欄の右端に、文字がある時だけ × を出し、押すと中身を消す（変更通知で絞り込みも解除）。Esc でも消す
- 枠を自前で描いている `FilterProc`（theme.cpp）で、右端に × の幅を取り（空の時も取っておき入力範囲を変えない）、非クライアント領域に描いて押下を受ける
- 文字の有無は、文字を変える操作の後に比べ、変わった時だけ枠を描き直す

## 2026-12-02: 設定「ページを替えても拡大率を保つ」
- オンにすると、同じフォルダ・書庫の中でページを替えても倍率を保ち、次のページは読み始めの端（上端と、右綴じなら右端・左綴じなら左端）を表示する。初期値はオフで、オフの時は今まで通り 100%・真ん中
- 別のフォルダ・書庫に移った時は 100% に戻す（大きさが変わることが多いため）
- ページを置く各所の「倍率 1・位置 0」を `ViewerResetView()` にまとめ、そこで判断する。端合わせは描く大きさが決まる描画の時に行う（2枚表示は2枚まとめて）

## 2026-12-02: ホイールを押し込みながら回すと拡大・縮小（既定の割り当て）
- マウス操作の種類に「中ボタン+ホイール上／下」（`mid_wheel_up` / `mid_wheel_down`）を足し、「なめらかに拡大／縮小」の既定に加えた。Ctrl+ホイールも残す
- ホイールが回った時に中ボタンが押されていれば（`MK_MBUTTON`）こちらとして扱う
- 割り当てファイルの版を 3 にし、版 2 以下を読む時はこの既定を補う（利用者がその操作を別の動作に割り当て済みなら足さない）
- 割り当ての入力待ちでは、中ボタンは離した時に決め、押している間にホイールが回ったら中ボタン+ホイールで決める
- 先に試したルーペ（レンズ型、画面全体型）は、拡大機能と重なるため取りやめた

## 2026-12-02: PDF を拡大してもぼやけないようにする
- PDF のページは画面の高さで描いているため、拡大すると引き伸ばされてぼやけていた
- 拡大している時（実画素で 1.15 倍より引き伸ばしている時）だけ、見えている部分をその倍率で描き直し（`PdfRenderRegion`、SourceRect）、ページの上に重ねる。0.15 秒落ち着いてから描く
- 重ねる絵はページ上の割合で位置を持つので、ズーム・スクロール・回転・2枚表示でもずれない。範囲が外れたり、さらに拡大したりしたら描き直す
- どのページの絵かは、表示中の絵をキャッシュから逆引きして（`CacheFindKey`）決める。絵が変わったら重ね絵は使わない。画像ファイルの表示は変えない（拡大した画面が直す前と1画素も違わないことを確かめた）
- 計算は `sharp_region.h` に分け、単体テストを追加。全体を大きく描き直す案は 1600% で数百MBになるため採らなかった

## 2026-12-02: PDF 対応を説明に書く
- ヘルプ（12言語）の「書庫ファイルを開く」に、PDF も本として開けることを足した
- ファイル一覧の種類の列で、PDF を「PDF 文書」等と表示する（今までは「pdf ファイル」）
- README の対応形式の表に PDF を足した。winget の説明は次の公開の時に直す

## 2026-12-02: PDF を「本」として開く（試作、Windows の PDF 機能）
- `.pdf` を書庫の拡張子に加え、`archive.cpp` の入口（一覧・1ページ・一括）で `pdf.cpp` に回す。一覧・先読み・サムネイル・2枚表示・右綴じは書庫の仕組みのまま
- `pdf.cpp`: Windows.Data.Pdf（C++/WinRT）で1ページずつ BMP に描く。高さはいちばん大きいモニターの高さ。開いた PDF は1つ覚え、更新日時と大きさが変われば開き直す。STA のスレッドでは別スレッドで待つ
- 鍵付きは「暗号化」、壊れたもの・空は「開けない」として扱う
- 速さ（高さ 1080）: 最初の1ページ約 0.2 秒、以降 15〜60 ms。高さ 2160 でも 25〜75 ms
- PDF を描いた後は、終了時に PDF 機能の後片付けで終了コードが 2170 になった（WinMain は 0 を返している。同じ報告が他のアプリにもある）。保存と解放の後、PDF を描いた時だけ TerminateProcess で終える
- 試作の範囲外: 拡大時の描き直し、文字の選択・検索、パスワード入力、関連付け

## 2026-12-02: キャッシュの既定値を 1024MB にする
- 以前の既定値 512 のままの設定は、一度だけ 1024 にする（印は `cacheDefaultVersion`）。ほかの値と、その後に選んだ 512 は変えない
- 先読みの改善の後に測り、大きい画像でも使用量が 0.9GB ほどに収まることを確かめてから変えた（改善前は、上限 512 でも追い出しの繰り返しで 3.3GB に達していた）

## 2026-12-02: 先読みのむだをなくす
- **近いページを追い出さない**: キャッシュに順位（表示中からの近さ）を持たせる（`cache_policy.h`）。先読みは、入りきらないページを復号しない。以前は、遠いページが「次のページ」を追い出していた
- **終わった復号を捨てない**: ページを送っても、範囲の中なら使う。同じページを二重に復号しない。中身が変わった可能性のあるもの（書庫の置き換え、フォルダの変更、全消去）は、通し番号（`CacheEpoch`）で捨てる
- **書庫の復号を最大4列に**: 取り出し（1列）の後だけ
- 設定で上限を下げたら、すぐに減らす

## 2026-12-02: 設定とヘルプの文章、文字の背景
- 実際の動きと違う説明（フィルターの場所、Ctrl+0、履歴、ごみ箱、反映の時期など）を12言語で直し、載っていない機能を足す
- 言葉を揃える（本棚 / 単独表示 / 割り当て / 初期値に戻す）
- **ヘルプの名前は `{キー}` で書き、表示する時に画面の文言へ置き換える**（`text_format.h`）。翻訳ごとに、画面のメニュー名と違う言葉になっていたため
- 右クリックのキーの表示を、今の割り当てから作る。削除の確認は `%s` の位置に名前を入れる（書式としては扱わない）
- ライトで文字の後ろに灰色の帯が出るのを直す。`WM_CTLCOLORSTATIC` で `COLOR_BTNFACE` を返していて、タブの地と色が違った
- **残り**: 「開く」の種類に、対応していない heic があり、flv・ts・mpg・ogg・opus などがない

## 2026-12-02: ページ送りボタンを左右逆にする設定
- **理由**: 右綴じの漫画では左が次のページなので、leeyes と同じ向きを選べるようにする。初期値はオフ。キー・ホイール・綴じ方向とは連動しない
- ボタンの番号（`TB_SETCMDID`）だけを入れ替えるので、絵・場所・ページ数は変わらず、説明は働きに合わせて変わる
- この4つの説明が日本語の直書きだったので、各言語の文言にする

## 2026-12-01: 昇順・降順を独立したボタンにする
- 見出しの行の右端の ▲ ▼ で、ワンクリックで切り替える。並べる項目のメニューからは外し、同じ項目を選び直しても向きは変えない
- 並べ替えは、ツリーを作り直さずに項目を並べ直す（本棚も）。選択・開閉・画像は変わらない。選択が見えていれば画面の同じ高さに、見えていなければ同じスクロール位置に保つ
- 途中の動きを見せない（`LockWindowUpdate`）。`WM_SETREDRAW` では、再開したときにツリーが位置を決め直して動くのが見える
- 見出しの行のボタンは、ツリーのスクロールバーの上に出さない
- 並べ替えでもファイルの情報は `GetPathInfo` で得る。1回の比較ごとに調べていたため、応答しないネットワークのお気に入りがあると固まり得た

## 2026-12-01: ツリーに「開いている場所を表示」ボタン
- 開いている書庫・フォルダまでツリーを開いて選択する（既存の `RevealCurrentPath`）。見えていなければ中ほどに出す。画像と一覧は変えない
- 一番上へ・一番下へ の間に置く。狭いときは、このボタンから先に隠す（今までの2つを減らさない）。1つ分の幅しかなければ、このボタンだけ出す

## 2026-12-01: シンプルモードを再起動後も引き継ぐ
- 切り替えた時に保存する。全画面への出入りでは一時的に外れるだけなので保存せず、全画面のまま終了しても前の状態を引き継ぐ

## 2026-12-01: テーマと言語を選んだ時にすぐ切り替える
- 選ぶとメイン画面と設定画面の両方に反映し、OK で保存、キャンセルで開いた時のテーマに戻す
- 設定画面の独自の描画は、付けたまま今の明暗を見て切り替える。ライトで開いたままなら付けない
- 言語も同じ。画面を作り直すと編集中の値が消えるので、部品と文言のキーを控えて文字だけを入れ替える
- ツリーを作り直す処理（`RefreshTree`）で選択が外れていたので、選択も戻す
- 開いたまま切り替えるときは、ダイアログに `WM_THEMECHANGED` を送る（覚えている背景の色がボタンの四隅に残るため）
- プルダウンの一覧は、ダークを許可すると選択行が白地に白文字になるので、許可しない

## 2026-12-01: お気に入り・本棚の改善
- **改名**: お気に入りと本棚のパスを追従させる（フォルダなら中のものも）。ツリーの編集中に作り直さないよう、`WM_LIBRARY_CHANGED` で後から反映
- **応答しないネットワーク**: 登録したものの有無を裏で調べる（`path_info`）。1つの処理で順に調べ、届かない共有の中は調べない。結果が来るまでは名前から種類を推測
- **本棚**: 並び順の日時・サイズ・種類が効かなかったのを直す。棚の削除に確認。解除は押した棚だけ（ほかの場所では棚を選ぶ）。まとめて追加して保存は1回。追加メニューの99個の上限をなくす
- 見つからないものは、アイコンを薄くする

## 2026-12-01: お気に入り・本棚・履歴のデータ消失
- **名前の括弧**: 名前に `{` `}` があると、区切りと間違えて本棚と履歴から消え、次の保存で失われた。文字列の中を飛ばす走査（`json_scan.h`）に変え、読み書きを `bookshelf_format.h` / `history_format.h` に分けて往復を試験する。読めないものが1つでもあれば `.bak` を残す
- **お気に入り**: 正常終了時にしか保存していなかった。変更のたびに保存し、シャットダウン（`WM_ENDSESSION`）でも履歴と一緒に保存する
- **複数起動**: 変更の直前にファイルを読み直してから変更する。読み直し〜保存は名前付きミューテックスで重ならないようにする
- 開発中に起動中の karikari を強制終了していたため、お気に入りの変更が失われ得た。以後は閉じる操作で終了させる

## 2026-12-01: デザインのずれ10件の修正
- **ナビバー**: 文字を横に置く方式（`TBSTYLE_LIST`）をやめ、絵をボタンの中央に置く。▼ を絵に寄せる
- **見出しの行**: 「全削除」「本棚」「履歴」が、日本語以外で切れていた。文字の幅から並びを決める（`ComputeHeader`）。狭いときは、一番上へ・一番下へ → 見出しの文字 の順に隠す。上端も並び順ボタンに揃える
- **設定**: ボタンの幅を文字に合わせる
- **ページ数・ズーム率**: 古い標準フォントをやめ、背景をツールバーに合わせる
- **フォルダの見出し**: 左に余白。**フィルター**: 1行の入力欄は文字を上下の中央に置けないので、`WM_NCCALCSIZE` で上に余白を作り、枠も自分で描く
- 拡大率 125% / 150% は対象外（固定ピクセルの指定が多く、別の作業）

## 2026-12-01: シンプルモードの「S」を隣のアイコンに揃える
- **理由**: 行の高さで中央に置いていたため3px下にずれ、小さく、太かった。大きく描いて実際の範囲を測り、高さ23pxに縮めて置く
- 前の画像が使われないよう、キャッシュ名を `navbar_right2` に変えた

## 2026-12-01: ツリーの「一番上へ・一番下へ」ボタン
- **理由**: ツリーが長いと、端までスクロールするのが大変
- 見出しの行（通常・本棚）に置く。動かすのはスクロールだけで、選択・開閉・表示中の画像は変えない。押した後は、キー操作の対象を元の場所へ戻す
- サイドバーが狭いときは、重なるので隠す（`TreeScrollButtonsFit`）。履歴は一覧なので付けない

## 2026-12-01: 設定画面のフォントの解放漏れ
- 設定画面を開くたびに GDI が2つ増えていた（1.2.2 以前から）。閉じた後にフォントを捨てる
- アプリの終了で抜けた時は、画面がまだフォントを使っているので捨てない

## 2026-12-01: ダークモード
- **理由**: サイドバーと上部のバーが白く、目がつらい。画像の画面は対象外
- **設定**: 「テーマ」= ライト（初期値）/ ダーク。再起動なしで反映。ハイコントラスト中は暗くしない
- **方式**: `theme.cpp` に色と適用処理を集約。公式の機能に加え、uxtheme の非公開関数（序数 133 / 135 / 136。ビルド 18362 以上のみ）とメニューバー描画の非公開メッセージを使う。公式の手段だけではメニューバーとスクロールバーが白く残るため
- **ライトは変えない**: 独自の描画はダークの時だけ通す。アイコンのキャッシュも、ダークだけ `_dark` を付けて分ける
- **気づき**: チェックボックスは `CDDS_PREERASE` で `CDRF_SKIPDEFAULT` を返すと `CDDS_PREPAINT` が届かない。標準の選択色と入力欄の案内文は暗い背景に埋もれるので、自分で描く
- **ツリーの開閉マーク**: ダーク用テーマでは ＞ になるため、ライトと同じ［＋］［－］を `CDDS_ITEMPOSTPAINT` で重ねて描く。途中が見えないよう、ダークの時だけ二重バッファにする
- **対象外**: 確認メッセージ、Windows 側の画面

## 2026-12-01: 正式版 1.2.2
- インストーラーの12言語化と、初回の言語の自動選択を配布する

## 2026-12-01: インストーラーの12言語化と、初回の言語の自動選択
- **理由**: インストーラーは日本語と英語だけで、選んだ言語もアプリに伝わらず、初回は必ず日本語だった。言語を変える画面も日本語で出る
- **初回の言語**: インストーラーが `install_language.txt` に書いた言語、なければ Windows の表示言語（未対応なら英語）。`settings.json` がある人の言語は変えない
- インストーラーの言語の名前（`japanese` など）は変えない。前回の選択が名前で記録されているため
- 付属していない3言語の翻訳は `installer/Languages/`（出どころは同じ場所の README）

## 2026-12-01: 正式版 1.2.1
- 更新の案内と、不具合9件の修正を公開する。1.2.0 以前は案内が出ないため、説明文で手動の更新をお願いする
- README に、起動時の更新確認（通信）を記載

## 2026-12-01: 調査で見つけた9件の修正
- **履歴**: 名前で探していたため、別の場所の同名の書庫が開いた。行ごとのパスで開く（ホバーも）
- **削除**: ごみ箱に入らないときは Windows が確認する（`FOF_WANTNUKEWARNING`）。残っていれば一覧から消さず、表示し直す。2か所の重複を `DeleteFileWithUI` に集約。ネットワークドライブでの確認画面は実機で未確認
- **縦長・横長の画像**: 長い側に合わせて縮め、800×20000 が 100×2500 になっていた。短い側も表示領域の2倍を保つ（`DecodeSize`）。GPU の上限 16384 と3200万画素を超える分は縮む（同じ画像で 655×16384）
- **元の大きさ**: 縮小後の大きさで「等倍」・解像度・見開きを決めていた。ビットマップの DPI に元の大きさを持たせ、`GetSize()` で得る
- **EXIF の向き**: JPEG・TIFF・WebP に対応。PNG は WIC が読めず、AVIF/HEIC はデコーダが回す
- **ページ送り**: 一覧の選択を合わせるときの通知で `GoToFile` が二重に呼ばれ、先読みの向きが常に前になっていた
- **長いパス**: 固定長の配列への `wcscpy_s` をなくし、`longPathAware` を付けた。ドロップはウィンドウ全体で受ける。削除は API の制限で260文字まで
- 拡張子の一覧を `file_utils.h` に集約
## 2026-12-01: 起動時の更新確認と、更新リンクの修正
- **起動時の確認**: これまでヘルプのボタンでしか確認していなかった。起動の3秒後に裏で確認し（成功したら1日1回まで）、新しい版があればメニューバーに出す。ダイアログは閲覧を遮るため使わない。設定で止められる
- 見つけた最新版は設定に保存し、確認しない日も案内を出す。失敗時は何も出さず、次の起動で確認する
- **リンク（実機で確認済み）**: karikari 内の `ShellExecute` は成功を返すのに起動したプロセスがなく、ページが遅れて（または後ろの窓に）出ていた。理由は未解明（MTA・マニフェストは試験で否定）。登録コマンドから既定ブラウザを直接起動する（受け渡し約45ms、1回の試験）。起動できないときだけ `ShellExecute` に任せる。前に出す補助は、後から割り込まないよう karikari が前にある間だけ行う
- 確認結果はメッセージに載せない（届く前に窓が閉じると解放できない）。「vv1.2.0」の二重の v も修正
- 1.2.0 以前にはこの修正は届かないため、一度は手動での更新が必要
## 2026-12-01: 正式版 1.2.0
- ベータ 1.1.9 の後の修正（一覧の表示と改名、残像、シンプルモードのメニュー）を含めて公開する

## 2026-12-01: シンプルモードでもメニューを常に表示
- **理由**: サイドバーを残すようにしたため、カーソルでメニューが出入りするたびに画面全体が上下に動いていた。カーソル監視のタイマーは廃止
- 画像だけにしたいときは全画面を使う（メニューも隠れる）

## 2026-12-01: バーを出し直したとき、サイドバーに残像が残る不具合を修正
- **原因**: `MoveWindow` は今の画素を新しい位置へ写す。部品を1つずつ動かす途中で隣と重なり、隣の絵ごと写していた（写した部分は描き直されない）
- **修正**: 配置は `PlaceChild`（`SWP_NOCOPYBITS`）で行い、動いた部品だけを最後に描き直す。同じ位置なら何もしない

## 2026-12-01: 一覧の絞り込み・更新で、一覧や表示位置が壊れる不具合を修正
- **症状**: 書庫で絞り込むと一覧が空になる／フォルダの中身が変わると別の画像に変わる／絞り込み中の並べ替えで項目が消える／絞り込むと次へ進めない／別の場所へ移っても入力欄に文字が残る
- **原因**: 全項目・絞り込み後の一覧・現在位置を、約10か所が別々に書き換えていた。番号は一覧の変化でずれるのに、番号だけで覚えていた
- **修正**: 全項目の設定を `SetListItems` に集約。一覧の変更は `UpdateList` を通し、表示中のファイルをパスで探して位置と選択を合わせ直す（画像は読み直さない）
- **気づき**: 一覧の選択を変えると「利用者が行を選んだ」通知が来て画像が開かれる。合わせ直しの間は止める
- 改名の入力中に一覧が変わると、番号がずれて**別のファイルを改名する**おそれがあったため、対象をパスで覚える

## 2026-12-01: 2枚表示のとき、一覧の2つ目の選択行が見切れる不具合を修正
- **原因**: 選択した2行のうち、1行目だけを見える位置へスクロールしていた
- **修正**: 後ろの行から順に見せる（全部は入らないときは先頭の行を優先）

## 2026-12-01: ベータ版 1.1.9
- 1.2.0 の前に、プレリリースとして公開する。番号を 1.1.9 にするのは、更新確認が数字だけを比べるため（1.2.0-beta だと、正式版 1.2.0 の案内が出ない）
- 更新確認は `releases/latest` を見るので、プレリリースは既存の利用者に案内されない

## 2026-12-01: ポータブル版 zip の作成スクリプトを追加
- `scripts/make_portable.ps1`。手作業だったため手順が残っていなかった。中身は `karikari/` フォルダにまとめる
- 不足・版の不一致・ビルド後のソース変更・既存の zip があれば中止し、作成後に中身のハッシュを照合する

## 2026-12-01: Media Foundation のない Windows（N エディション）でも起動できるように
- **原因**: `MF.dll` / `MFPlat.dll` を起動時に必須としていた
- **修正**: 遅延読み込みにし、`MediaInit` で読めたときだけ使う。読めなければ mpv のみ

## 2026-12-01: 書き込めない場所では %APPDATA% に保存する
- **原因**: ポータブル版は exe の横にだけ保存する。書き込み禁止のフォルダや USB では、何も知らせずに設定がすべて失われていた
- **修正**: アクセス拒否・書き込み禁止のときだけ `%APPDATA%\\karikari` に切り替える。容量不足などでは切り替えない（保存先が行き来しないように）
- exe の横に設定があれば引き継ぐ。AppData に既にあるものは上書きしない。書き込めないポータブル版とインストール版は同じ設定を使う

## 2026-12-01: 画面外に復元されたウィンドウを画面内へ戻す
- **原因**: 保存した位置が今の画面内かを確認していなかった。別の PC へ持ち運ぶ、モニターを外すと、起動しても何も見えず、その位置がまた保存される
- **修正**: タイトルバーを掴めないときだけ、最も近い画面へ移す（`window_place.h`）。掴める位置は変えない
- 位置のない設定から起動すると 400x300 で開く不具合も修正（既定値の幅の計算が桁あふれしていた）

## 2026-12-01: 必要な DLL がないときに起動時に知らせる
- **原因**: zip を展開せずに中の exe を起動すると、Windows は exe だけを一時フォルダに取り出す。7z.dll がなく書庫が一切開けないが、ステータスバーにしか表示しなかった
- **気づき**: 7-Zip の入った PC ではそちらの DLL で動くため、開発機では再現しない。確認するときは参照先を書き換えた複製を使う
- libmpv だけがない場合は、意図して外していることがあるので起動時には知らせない
- 「再生できません」はページ番号で上書きされて見えていなかった。動画の画面に表示する

## 2026-12-01: シンプルモードでサイドバーを残すように変更
- **変更**: シンプルモードはバー（メニュー・ナビ・アドレス・ツール・ステータス）だけを隠す。サイドバーは S の状態に従う（通常モードと共通）。隠せば従来の「画像だけ」になる
- **理由**: 従来は全画面とほぼ同じ見た目だった。全画面=画像だけ、シンプル=バーなし、と役割を分けた
- **配置**: `LayoutChildren` は `showBars` 等を直接見ず、`ComputeUiVisibility` の結果で高さを決める（表示と配置が食い違わない）
- **メニューの自動表示**: 従来の範囲はツリーの見出しのボタンと重なり、押そうとするとボタンが下へ逃げる。サイドバーの上ではタイトルバーとメニューだけを範囲にした（`InMenuZone`）

## 2026-11-30: サイドバー非表示で再起動するとツリーが小さく表示される不具合を修正
- **原因**: 部品は表示状態・100x100 で作られ、非表示で起動すると位置決めを飛ばすだけで隠していなかった。表示/非表示の処理が約10か所に散らばり、全画面やシンプルモード中にも部品が出ることがあった
- **修正**: 状態から表示を決める規則を `ui_visibility.h` に集約し、`LayoutChildren` が必ず適用する。個別の `ShowWindow` は廃止
- **気づき**: `WM_SETREDRAW(TRUE)` は隠してあるウィンドウも表示状態にする。ツリーと一覧は直後に隠し直す（`AttachRedrawGuard`）
- 仕切り位置は、狭いウィンドウに合わせて縮めた値を保存しない（配置用と保存用を分けた）
- バー非表示時に、上下の仕切りをドラッグすると位置がずれる不具合も解消

## 2026-11-30: 一覧で Enter を押して書庫を開くと「読み込み中」のままになる不具合を修正
- **原因**: `NavigateTo` に一覧の要素を参照で渡し、その中で一覧を空にしていたため、パスが途中で解放されていた
- **修正**: パスを値で受け取る

## 2026-11-30: 動画の後に画像・書庫を開くと動画のUIが残る不具合を修正
- **原因**: フォルダへの移動が `isMediaMode` を下ろすだけで再配置しなかった。以降の処理は「動画モードではない」と判断し、隠れたビューアーに描き続けた
- **修正**: `ExitMediaMode` を唯一の入口にし、フラグだけでなく実際の表示状態も確認する
- 動画を開くとき、前の画像の非同期デコードを無効にする

## 2026-11-30: 遅い書庫で表示中のページを諦めないように（B4）
- **原因**: 展開の順番待ちが 2 秒を超えると、表示中のページでも黙って諦めていた（遅いソリッド 7z で再現）
- **修正**: 展開に優先度を付けた。表示中のページは別のページへ移るまで待ち、先読み等は譲る。先読み中の束に目的のページがあれば、中断せず届くのを待つ（ソリッド書庫で先頭からやり直さないため）
- 一括展開は1ページ終わるごとに格納し、中断されても終わった分を活かす。ソリッド書庫では1枚ずつの先読みをしない
- 読めなかったときは前の画像を消し、理由（破損・パスワード付き）をステータスバーに表示
- 50MB を超える書庫内画像は、キャッシュに入らないため表示できなかった。キャッシュを介さずに受け渡すよう修正

## 2026-11-30: 開いている書庫を削除・改名できるように（B2）
- 書庫を `FILE_SHARE_DELETE` で開く（書き換えは許可しない）。削除・改名後も、開いているハンドルで読み続けられる
- 同じ名前の別ファイルに置き換えられたら（更新日時・サイズで判定）、画像等のキャッシュを捨てて開き直す。展開のたびではなく 0.5 秒間隔で照合し、書庫を開くときは必ず照合

## 2026-11-30: 並び順を自然順に変更（B1）
- 1, 10, 11, 2 だったものを 1, 2, 10, 11 に（エクスプローラーと同じ `StrCmpLogicalW`）。一覧・書庫内・ツリー・本棚・前後の書庫移動のすべて
- 書庫内は区切りごとに比較し、同じフォルダのページを連続させる。同じ階層ではファイルをサブフォルダより前に置く（先頭の表紙のため）
- サムネイルとホバーの「最初の画像」を、書庫の格納順から並び順の先頭に変更

## 2026-11-30: 書庫の一覧キャッシュを廃止（B3）
- 実測で効果なし（200～50,000件で差は -21～+12ms）。キャッシュがあっても書庫自体は毎回開いていた
- 増え続け（実例 7,783 個）、開いた書庫の名前も残り、初回グリッド表示も遅くしていた
- 旧版の `arc_cache_*.dat` は起動後に裏で削除

## 2026-11-30: フォルダ監視の不具合を修正（A5）
- **原因**: 前の監視の完了を待たずに 0.5 秒ごとに再発行していた。停止時も完了を待たずにバッファを破棄し、後からカーネルが書き込む恐れがあった
- **修正**: 発行は完了後に1回だけ。停止イベントで待ち、取り消しの完了を確認してから破棄。まとめ待ち（300ms）も停止で中断

## 2026-11-30: 設定・データの消失を防止（A4）
- **原因**: 1MB を超えるファイルは読めず「空」とみなし、終了時に空で上書きしていた。書き込みも直接上書きで、途中で落ちると壊れた
- **修正**: 一時ファイルへ書いてから置き換え。読み込み上限を 64MB に。存在するのに読めなかったファイルは上書きしない。壊れている場合は `.bak` を残す

## 2026-11-30: 書庫の削除・改名時の排他を修正（A3）
- **原因**: `CloseCurrentArchive` が排他なしで書庫を閉じており、展開中のワーカーと競合した
- **修正**: `ArchiveSuspend`（ファイル操作を囲むスコープ）に置き換え。展開中のワーカーを中断させてから閉じ、操作が終わるまで開き直しも止める

## 2026-11-30: 細工された GIF で異常終了する不具合を修正（A2）
- **原因**: フレーム位置がキャンバス外だと `canvasW - frameLeft` が桁あふれし、範囲外へ書き込んだ
- **修正**: 切り取り範囲を `gif_blit.h` の純粋関数で計算。巨大なキャンバスはアニメーションにせず静止画として扱う
- 同種の点検で、書庫内 GIF のアニメと書庫内画像のコピーが、解放済みのデータを読む可能性のある書き方だったため修正（デコーダ・変換器は遅延読み込みする）

## 2026-11-30: 終了時クラッシュを修正（A1）
- **原因**: 実行中のスレッドプール処理とサムネイルのスレッドを待たずに、7z.dll などを解放していた。`e6d39de` で終了時の画像書き出し（偶然の待ち時間になっていた）を外し、頻度が増えた
- **見逃した理由**: テストが終了コードを確認していなかった。以後の動作テストは終了コード 0 を必須とする
- **修正**: `task_pool` を通して投入し、終了時に待つ。順序は「利用者データの保存 → 新規受付の停止 → 待機 → 解放」
- 展開中は 7z のコールバックで中断する。時間内に終わらない処理があれば、資源を解放せずに終了する
- 作業オブジェクト（`PTP_WORK`）の解放漏れも解消

## 2026-11-30: 「小さい画像も拡大する」設定を追加
- 「ウィンドウに合わせる」は最初から等倍が上限で、小さい画像を拡大しなかった。利用者の要望で設定を追加（既定オフ＝従来どおり）
- 1枚・見開き・回転・アニメ共通。規則は `view_scale.h` の純粋関数
- 自動拡大は2倍を超えても滑らかに描く（従来の2倍超ドット表示は、ズーム操作時のみ）
- 設定のOK時、`hwndMain` の再描画には子のビューアーが含まれないため、個別に再描画

## 2026-11-30: Windows 10 でアイコンが化ける不具合を修正
- **原因**: Segoe Fluent Icons は Windows 11 標準で、Windows 10 には無い。`CreateFontW` はフォントが無くても失敗しないため、MDL2 への切り替え（`if (!hFont)`）が働かなかった
- 描いたアイコンを `.cache` に保存して使い回すため、フォント指定を直すだけでは化けたまま残る
- **修正**: `icon_font` で実在を確認して選ぶ（Fluent → MDL2 → UI Symbol）。キャッシュ名にフォントと版を含め、旧キャッシュは起動時に削除
- 動画バーと本棚・履歴のアイコンには切り替え自体が無かったため、併せて対応

## 2026-11-30: 1枚/2枚混在時に戻ると画像が飛ぶ不具合を修正
- **原因1**: 戻る量を「今の表示枚数」で決めていた。見開きから戻ると、手前の横長画像や表紙が飛ばされた
- **原因2**: `isSpreadActive` は単独画像のデコード完了まで前の見開きのまま残り、連打・長押しで進むときも飛んだ
- **修正**: 表示枚数を `pagesInView` として即座に確定。戻り先は「進んできた記録」→「2つ前からの組が見開きか」の順で決める（`GoToPrevView`）
- 記録は見開き判定キャッシュと同時に消す。設定変更時も判定をやり直す
- ツールバー/メニューの前/次は、見開きの組をずらす操作として1枚ずつのまま

## 2026-11-30: 起動時の仮表示を廃止し、書庫を前回のページから再開
- **発端**: 消えたファイルの画像が起動時に表示された。`last_view.cache` を存在確認なしで表示し、`NavigateTo` は無いパスで何もせず戻るため残り続けた
- **廃止の判断**: 実測で効果は書庫70～100ms、フォルダはなし（約27ms遅化）。閲覧画像の複製が残る、動画を丸ごとコピーする、不具合の元になる欠点のほうが大きい
- 旧版の `last_view.cache` は起動時に削除
- 書庫を開けなかった場合、前の画像が残らないようビューアーを消去
- **再開**: 書庫は非同期で開くため、起動直後の `GoToFile(lastFileIndex)` が空振りして表紙になっていた。再開位置を `NavigateOptions` に持たせ、読み込み完了時に移動
- 再開位置は画像パスを優先し、なければ番号（ファイルの増減でずれないように）。フォルダも同じ規則
- 読み込み完了前に終了した場合は、前回の再開位置を保持

## 2026-11-30: マウスボタン長押しの連続実行
- キーと違い、マウスの DOWN は1回しか届かないため、押しっぱなしでページが進まなかった
- スレッドタイマーで連続実行。速度は Windows のキーリピート設定に合わせる
- 対象は前/次のページとズームのみ（全画面・削除などの誤連打を防ぐ）
- 停止判定は UP に加えて `GetAsyncKeyState` でも行う（ウィンドウ外で離すと UP が届かないため）
- `WM_TIMER` は溜まらず `WM_PAINT` より優先度も低いので、離した後に進み続けず描画も止まらない

## 2026-11-30: サイドボタンを割り当てられない不具合を修正
- **原因**: 「キー追加」直後のカーソルは受付ウィンドウの外（無効化中の設定画面の上）にあり、マウス入力がどこにも届かなかった
- **見逃した理由**: テストが受付ウィンドウへ直接 `PostMessage` しており、カーソル位置による配送先の違いを通していなかった
- **修正**: 受付中だけ `WH_MOUSE_LL` フックで中/サイド/ホイール/チルトを拾い、受付ウィンドウへ転送。前面のときだけ有効
- 左/右クリックは閉じるボタン等を妨げないよう対象外。案内文も12言語で更新

## 2026-11-30: マウス・特殊キーの割り当て
- 中/サイドボタン、ホイール、チルト、ダブルクリック、修飾キー+左右クリック、F13～F24、メディアキー等を割り当て可能にした
- **振り分け**: メインループの `PreDispatchInput` に集約。子ウィンドウごとのキー転送漏れと、未処理だった `WM_SYSKEYDOWN`（Alt+←/→ 等）もここで処理
- **範囲**: 中/サイドはウィンドウ全体、その他のマウス操作はビューアー/動画面のみ（リストのスクロールを守るため）
- **左右クリック単独は割り当て不可**: パン・動画クリック・コンテキストメニューを守るため
- **保存形式**: `keybindings.json` に `_version: 2` を追加。旧形式には既定のマウス割り当てだけを補う
- **共通化**: 純粋関数を `input_utils.h` に集約し、テスト側の重複実装を廃止
- **設定画面**: 重複時の付け替え確認、個別削除、キャンセル時の復元を追加
- **気づき**: 設定画面は `CreateDialog` 製なのに `EndDialog` で閉じており、破棄されずモーダルループが残る構造だった。`DestroyWindow` に変更
- **気づき**: Windows 標準のマウスボタンは5つまで。6つ目以降は付属ソフトでキーに割り当ててもらう
- **挙動差**: 高分解能ホイールは 120 単位で累積。割り当てのない修飾キー+ホイールは何もしない（以前は Shift+ホイール等もページ送り）
- ゲームパッドと独自 HID は対象外（`InputType` に種別を足せる構造）

## 2026-04-20: ファイル > 開くメニュー項目を非表示 (問題保留)
- ファイルダイアログが STA ワーカースレッド上でも `CoCreateInstance(CLSID_FileOpenDialog)` で応答しない問題を保留
- 現状: メニュー「ファイル」は「終了」のみ表示
- 開くダイアログのコード (`ShowFileDialogOnSTA`) は残置、キーバインド `Ctrl+O` `Ctrl+Shift+O` も残置（今後の調査用）
- 診断 MessageBox は削除（誤ってショートカット押した時のスパム防止）
- 真の原因候補（次回調査用）: 環境依存のシェル COM サーバー登録、アンチウイルス干渉、OneDrive 等のシェル拡張、MTA 初期化 DLL の特定

## 2026-04-20: ファイルダイアログ最終解決 - STAワーカー + 協調メッセージポンプ
- 診断で判明: アプリ起動時の最初の `CoInitializeEx(APARTMENTTHREADED)` が `RPC_E_CHANGED_MODE (0x80010106)` を返す → main() に入る前から MTA 確定
- 原因候補: リンクDLL（`windowscodecs.dll` / `d2d1.dll` / `libwebp` 等）の DllMain が COM を MTA 初期化している
- `CoUninitialize()` で剥がせない（他のコンポーネントが MTA 参照を保持）
- MTA メインスレッドから `IFileOpenDialog::Show()` 呼ぶと COM マーシャリング経由になり応答不能
- **解決**: 専用 STA ワーカースレッドでダイアログ実行、メインスレッドは `MsgWaitForMultipleObjects(QS_ALLINPUT)` で協調的にメッセージポンプ回しつつ待機
- `ShowFileDialogOnSTA()` ヘルパー関数を `command.cpp` に追加
- ダイアログ中はメインウィンドウ `EnableWindow(FALSE)` で操作禁止（完了後 `TRUE`）
- 「開く」「フォルダを開く」の両方に統一適用
- 補足: `GetOpenFileNameW` も内部でシェル COM を使うため同じ問題。この STA ワーカー方式が根本解

## 2026-04-20: ファイルダイアログのフリーズ - 真の原因特定と修正
- 症状: `IFileOpenDialog::Show` / `GetOpenFileNameW` いずれもメインスレッドで呼ぶとフリーズ
- **真の原因**: 診断で確認したところ、メインスレッドの COM アパートメントが **MTA (type=1)** になっていた
- `SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)` を先に呼ぶと、内部で COM が MTA で初期化されてしまう
- その後の `CoInitializeEx(COINIT_APARTMENTTHREADED)` は `RPC_E_CHANGED_MODE` で失敗し、フォールバックで MTA 初期化
- IFileOpenDialog は **STA 必須**で MTA スレッドから Show すると応答なしに固まる
- **修正**: `main.cpp` で `CoInitializeEx(COINIT_APARTMENTTHREADED)` を `SetProcessDpiAwarenessContext` より先に呼ぶよう順序変更
- これで MainThread が STA で動作、IFileOpenDialog が正常表示

## 2026-04-20: 「開く」ダイアログのフリーズ根本修正
- 既存の `ShowSettingsDialog` / `ShowHelpDialog` と同じパターンに統一
- 別スレッド + `PostMessage` のアプローチを廃止（ダイアログが親ウィンドウの所有関係を失い非表示になっていた）
- **新実装**: UI スレッド直呼び + `EnableWindow(hwnd, FALSE)` → `pDlg->Show(hwnd)` → `EnableWindow(hwnd, TRUE)` → `SetForegroundWindow(hwnd)`
- `IFileOpenDialog` は内部でメッセージポンプを持つので UI スレッドブロックにはならない
- `WM_FILE_DIALOG_RESULT` メッセージと `<thread>` include を削除

## 2026-04-20: 「開く」「フォルダを開く」ダイアログのフリーズ修正
- 原因: `IFileOpenDialog::Show` を UI スレッドで同期呼び出しするとアプリ全体がフリーズ
- 修正: 別スレッド（STA 初期化済み）でダイアログを表示、結果を `PostMessage(WM_FILE_DIALOG_RESULT)` で UI スレッドに送信
- UI スレッド側: `WM_FILE_DIALOG_RESULT` ハンドラで `NavigateTo(path)` 実行
- 新定数 `WM_FILE_DIALOG_RESULT = WM_APP + 20` (`app.h`)
- ファイル/フォルダ共通ケースに統合（`folderMode` フラグで切替）

## 2026-04-20: ナビバー右側に「S」シンプルモードボタン追加
- `kNavButtonsRight` に `{ IDM_NAV_SIMPLE_MODE, L"S", L"シンプルモード" }` を追加
- ツールチップ処理 (`HandleNotify`) に `IDM_NAV_SIMPLE_MODE` ケース追加
- ボタン数変化で `navbar_right.cache` は自動再生成（既存の仕組み）
- 画像ツールバーの icon 文字列はフォント Segoe Fluent Icons で描画されるが、ASCII "S" はフォールバック描画でそれなりに見える

## 2026-04-20: ナビゲーションバー非表示トグル追加
- 表示メニューに「ナビゲーションバー非表示」項目追加、`N` キーで切替可能
- `IDM_NAV_TOGGLE_NAVBAR` / `g_app.showNavBar` を追加
- `LayoutChildren`: `showNavBar=false` のときナビバー領域をスキップ（`y` 加算なし）
- 全画面/シンプルモードからの復帰時、`showNavBar` の状態を尊重
- 設定 `showNavBar` を `settings.json` に永続化
- 12言語対訳追加（Hide navigation bar 系）
- メニューチェック ✓ は非表示時に表示（サイドバー/ツールバーと同流儀）

## 2026-04-20: メニュー項目のラベル変更とチェック反転
- 「サイドバー表示切替」→「サイドバー非表示」、非表示時 (showSidebar=false) に ✓
- 「バーを隠して広く表示」→「ツールバー非表示」、非表示時 (showBars=false) に ✓
- 12言語すべて「Hide X」系の訳に変更。`menubar.cpp` のチェック判定を `!showSidebar` / `!showBars` に反転

## 2026-04-20: シンプルモードでメニューバーを自動ホバー表示に
- シンプルモード中は初期非表示、カーソルをウィンドウ上端に近づけたときだけメニューバーを表示
- 実装: 150ms タイマーでカーソル位置をポーリング、上端から `SM_CYCAPTION + SM_CYMENU + 10px` 以内 or ドロップダウン開中ならメニュー表示
- `window.cpp`: `kSimpleMenuTimer`, `g_simpleMenuShown`, `g_menuPopupActive` を追加。`WM_INITMENUPOPUP` で popup active フラグ ON、`WM_MENUSELECT(0xFFFF,0)` で OFF
- `command.cpp`: `IDM_NAV_SIMPLE_MODE` 入口で `SetMenu(null)` + `SetTimer`、出口で `KillTimer` + `SetMenu(GetMainMenu())`
- `ToggleFullscreen`: 全画面中はタイマー停止、シンプルモード復帰時に再開

## 2026-04-20: シンプルモード → 全画面 のちらつき修正
- 原因: `ToggleFullscreen` がシンプルモード解除のため `SendMessage(WM_COMMAND, IDM_NAV_SIMPLE_MODE)` を送っており、UI要素が一瞬 `SW_SHOW` → 再び `SW_HIDE` されてちらついていた
- 修正: シンプルモード解除処理を呼ばず、`g_app.simpleMode` フラグだけ直接フリップする
- 理由: シンプルモードでは UI は既に全部 `SW_HIDE` 状態なので、全画面化でメニューバーを消すだけで視覚的に同等になる。SW_SHOW/HIDE の往復を省けばちらつかない
- 全画面解除時も同様に、復帰先がシンプルモードなら UI の `SW_SHOW` 処理をスキップする分岐を追加

## 2026-04-20: シンプルモード ⇄ 全画面 の往復対応
- シンプルモード中に F11 で全画面化 → F11 で解除したときシンプルモードに戻るようにした
- `ToggleFullscreen` に `static bool s_wasSimpleMode` を追加し、全画面に入る前の状態を記憶。解除時に復帰

## 2026-04-20: 全画面モードでメニューバーも非表示に
- `ToggleFullscreen` で `SetMenu(hwnd, nullptr)` を追加、解除時に `SetMenu(hwnd, GetMainMenu())` で復帰
- 全画面モードは「画像のみ」、シンプルモードは「メニュー + 画像」の使い分けが明確化

## 2026-04-20: シンプルモード/メニューチェック微調整
- シンプルモード時にメニューバーを残すよう変更（`SetMenu(hwnd, nullptr)` 削除）。メニューから解除できるようになり UX 向上
- 綴じ方向切替のメニューチェック（✓）を削除。綴じ方向は LTR/RTL の二値だがユーザー視点では「アクション」のため、チェック状態表示は不要
  - `GetMainMenu()` は実質未使用になったが将来用途のため残置

## 2026-04-20: メニューに選択中モードの ●/✓ マーカー追加
- 「表示」メニューを開くと、現在選択中のモードに視覚マーカーが表示されるようにした（leeyes スタイル）
- **排他グループには ●** (`CheckMenuRadioItem`)
  - 表示モード: 単独/見開き/自動（`IDM_VIEW_SINGLE..IDM_VIEW_AUTO`、連番 310-312）
  - スケール: ウィンドウ/幅/高さ/等倍（`IDM_VIEW_FIT_WINDOW..IDM_VIEW_ORIGINAL`、連番 304-307）
- **トグル項目には ✓** (`CheckMenuItem` + `MF_CHECKED`)
  - 全画面 / シンプルモード / サイドバー / バー一括 / 綴じ方向(RTL)
- 新関数 `menubar.cpp::UpdateMenuCheckStates(HMENU)` を `WM_INITMENUPOPUP` ハンドラから呼ぶ
  - メニュー展開直前に毎回チェック状態を同期 → 状態管理ロジックの重複無し

## 2026-04-20: 「開く」メニュー修正
- メニュー項目「画像を開く...」→「開く...」にリネーム（12言語全て）。画像/書庫/動画すべてを対象にする実態に合わせた
- `GetOpenFileNameW` をやめて `IFileOpenDialog` に統一
  - 理由: `GetOpenFileNameW` ダイアログが親ウィンドウ裏に隠れる/応答しない問題が発生
  - `IFileOpenDialog` は Vista+ のモダンダイアログで Z オーダーが正しく、挙動が安定
  - `COMDLG_FILTERSPEC` で画像/書庫/動画フィルタを指定
- `commdlg32` リンクおよび `commdlg.h` インクルードを削除（不要になったため）

## 2026-04-20: メニューバー + シンプルモード追加
- **メニューバー**（ファイル / 表示 / ヘルプ）を追加
  - 新規ファイル `src/menubar.cpp/h`: `BuildMainMenu()` で `HMENU` を構築、`CreateMainWindow` で `SetMenu` 適用
  - ファイル: 画像を開く (Ctrl+O) / フォルダを開く (Ctrl+Shift+O) / 終了
  - 表示: 単独・見開き・自動 / スケール4種 / 回転・綴じ / 全画面 (F11) / シンプルモード (X) / サイドバー (S) / バー一括 (T)
  - ヘルプ: ヘルプ (F1) / バージョン情報 (既存 ShowHelpDialog の About タブを開く)
  - 言語変更時は `RebuildUI` 内で `RebuildMainMenu(hwnd)` を呼んで再構築
- **新コマンド ID**: `IDM_FILE_OPEN/OPEN_FOLDER/EXIT`, `IDM_HELP_ABOUT`, `IDM_NAV_SIMPLE_MODE`, `IDM_VIEW_FULLSCREEN`
- **ファイルを開く**: `GetOpenFileNameW` (comdlg32) を使用。画像/書庫/動画のフィルタを指定
- **フォルダを開く**: `IFileOpenDialog` with `FOS_PICKFOLDERS`（モダンな Windows 7+ ダイアログ）
- **シンプルモード (`simpleMode`)**: 新規フラグ、永続化しない（誤って簡素化のまま終了→迷子を防ぐ）
  - 有効時: メニューバー除去 (`SetMenu(hwnd, nullptr)`) + ナビバー含む全UI要素を `SW_HIDE`
  - 解除時: `GetMainMenu()` で保持した `HMENU` を復帰 + `showBars`/`showSidebar` 状態に基づいてモード別に再表示（`GetTreeMode()` 参照）
  - `LayoutChildren` の `isFullscreen` 分岐に `|| simpleMode` を追加して、ビューアーを全面配置
  - **全画面との排他**: `ToggleFullscreen` 冒頭で `simpleMode` を解除。シンプルモード中に F11 を押すと自動解除後に全画面化
- **キーバインド追加**: `simple_mode (X)`, `file_open (Ctrl+O)`, `file_open_folder (Ctrl+Shift+O)`
- **i18n**: 12言語に `menu.file/view/help/open/open_folder/exit/about/simple_mode` を追加（合計 96 エントリ）
  - pt-BR は es と別訳（Arquivo / Exibir / ...）、その他は個別に翻訳
- **help.cpp**: `ShowHelpDialog(hwnd, initialTab)` に任意引数追加（バージョン情報メニューから About タブで開くため）
- **CMakeLists.txt**: `src/menubar.cpp` を追加、`comdlg32` をリンクに追加
- 設計判断: 既存の `ToggleFullscreen` パターンを参考にシンプルモードを設計。ウィンドウスタイルを変えない分、実装はシンプル
- 気づき: メニュー ID に `WM_TOGGLE_FULLSCREEN` を流用しようとしたが、WM メッセージ定義 (0x8002) のため新規 `IDM_VIEW_FULLSCREEN` を追加した方が整合性が良い

## 2026-04-20: サイドバー（ツリー+ファイルリスト）表示切替ボタン追加
- ナビバー右側に `IDM_NAV_TOGGLE_SIDEBAR` を追加（`kNavButtonsRight` の先頭）
  - アイコン: `\uE700` (GlobalNavButton / ハンバーガー)
  - ショートカット: `S` キー（`toggle_sidebar` アクション）
  - ツールチップキー: `nav.toggle_sidebar`（12言語対応）
- 状態フラグ: `g_app.showSidebar` (bool) を追加、`settings.json` に `showSidebar` として永続化
- `command.cpp::HandleCommand` で `IDM_NAV_TOGGLE_SIDEBAR` ケースを追加
  - 非表示時: ツリー/フォルダラベル/ソートボタン/サイドバースプリッター/メインスプリッター/フィルタボックス/ファイルリスト/本棚ツールバー/履歴ツールバー/履歴リスト等を `SW_HIDE`
  - 再表示時: `GetTreeMode()` で現在モード（通常/本棚/履歴）を判定し、モード別に該当要素を `SW_SHOW`
- `window.cpp::LayoutChildren` で `!showSidebar` のとき `leftW = 0, rightX = 0, rightW = clientW` としてビューアー全幅化、サイドバー関連の `MoveWindow` をスキップ
- 設計判断:
  - 既存の `showBars`（アドレス/ツール/ステータスの3バー）と独立した別機能として追加
  - サイドバー再表示時のモード復元は `GetTreeMode()` を参照することで `ShowBookshelfTree()` 等の既存モード切替ロジックと競合しない
  - `mainSplitPos` は非表示時も保持 → 再表示時に元の幅に戻る
- 気づき: `{L"nav.toggle_bars", L"Ocultar barras"}` が es と pt-BR で重複していたため `replace_all` を使う必要があった（両言語とも同じ訳語で問題なし）

## 2026-04-17: 3バー表示切替を1ボタンに統合
- 直前に実装した 3 つの独立トグル（アドレスバー / ビューアーツールバー / ステータスバー）を 1 ボタンに統合
- コマンド ID: `IDM_NAV_TOGGLE_ADDRESSBAR/VIEWERBAR/STATUSBAR` → `IDM_NAV_TOGGLE_BARS`
- 状態フラグ: `showAddressBar/showViewerToolbar/showStatusBar` → `showBars` 単一 bool
- アイコン: `\uE740` (FullScreen) — 「バーを隠して画像を広く見る」イメージ
- 設定キーも 1 つに統合: `settings.json` の `showBars`
- 設計判断: ユーザー要望が「細かい個別制御」から「画面を広くするボタン」にシフト。3 ボタンは過剰だったため単純化
- 気づき: ボタン数が変わると `navbar_right.cache` のイメージ数期待値と不一致となり、自動再生成される（前回仕込んだ仕組みが機能）

## 2026-04-17: ステータスバー表示切替ボタン追加（後に統合）
- 一度 3 つ目のトグルボタンとして実装したが、上記で 1 ボタンに統合

## 2026-04-17: プレビューツールバー/アドレスバー表示切替ボタン追加（後に統合）
- ナビバー右側に 2 つのトグルボタンを追加（アドレスバー用、プレビューツールバー用）
  - `IDM_NAV_TOGGLE_ADDRESSBAR` (211) / `IDM_NAV_TOGGLE_VIEWERBAR` (212)
  - アイコン: Segoe Fluent Icons `\uE756` (Type) / `\uE8B7` (Tools)
  - 設計判断: 押下=非表示の直感設計（押されている＝隠している状態）
  - 2ボタンで独立制御できるようにした（ユーザー要望）
- レイアウト: `LayoutChildren` でフラグに応じて高さをスキップ
  - アドレスバー: `g_app.showAddressBar` が false なら `y` 加算をスキップ＋`SetAddressBarVisible(false)`
  - ビューアーツールバー: `viewerToolbarOffset = showViewerToolbar ? kViewerToolbarH : 0`
- 永続化: `settings.json` に `showAddressBar` / `showViewerToolbar` を追加
  - 起動時 (`main.cpp`) に `g_app` へ反映
- 右ナビバーがセパレータ非対応だったので、`CreateRightIconImageList` でセパレータをスキップ、`CreateNavBarRight` で `BTNS_SEP` 対応
- キャッシュ数が期待値と異なるとき `navbar_right.cache` を再生成（ボタン数変更に追従）
- ツールチップハンドラの条件を `hwndNavBar || hwndNavBarRight` に拡張（以前は右バーのツールチップが効いていなかった）
- 気づき: `g_breadcrumb` が `addressbar.cpp` 内の static だったので、可視性制御用に公開関数 `SetAddressBarVisible` を追加

## 2026-04-16: 書庫→フォルダ切替時のListViewハイライト残りを修正
- 書庫読み込み後にツリービューでフォルダをクリックすると、ファイルリストにハイライトが残るバグを修正
- `PopulateListView()` でアイテム数更新前に `LVM_SETITEMSTATE` で全選択状態をクリアするよう変更

## 2026-04-16: ソート種別変更時の昇順リセットを修正
- ファイルリストのソート列を変更すると昇順にリセットされるバグを修正
- `filelist.cpp` の `SortFileList` 関数で、列変更時に `g_sortAscending = true` を設定していた行を削除
- `command.cpp` の本棚/ツリーソートでも、種別変更時に `false`（昇順）にリセットしていたのを `curDesc`（現在の方向を維持）に修正
- これにより、降順で閲覧中に別の種別でソートしても降順が維持される

## 2026-04-04: プロジェクト初期構築
- プロジェクト構造を作成（CLAUDE.md, CMakeLists.txt, src/main.cpp）
- 技術スタック: C++17 + Win32 API + Direct2D + WIC
- 最速を目指す設計方針を決定
  - Direct2D + WIC統合（YCbCr最適化）がWindows画像ビューアの最速解
  - メモリマップドファイル、GPUデコードは不要と判断
  - libjpeg-turbo単体よ��WIC+D2D統合の方が画像表示トータルで速い

## 2026-04-04: UI骨格構築
- main.cppを分割: app.h, decoder, viewer, window, navbar, addressbar, statusbar, splitter
- leeyez_kaiと同等のUIレイアウトをWin32ネイティブで構築
  - ナビバー（ToolBar + Segoe Fluent Iconsアイコン）
  - アドレスバー（Static + Edit）
  - スプリッター（垂直/水平、ドラッグリサイズ対応）
  - 左サイドバー: TreeView + ListView（上下分割）
  - 右ビューアー: ビューアーツールバー + Direct2D描画（黒背景）
  - ステータスバー（4パート）
- 設計判断: グローバルAppState構造体でシンプルに開始、スプリッターはカスタムウィンドウクラスで再利用可能に

## 2026-04-04: フォルダナビゲーション + ページめくり + ズーム/パン
- 新規ファイル: filelist.cpp/h, tree.cpp/h, nav.cpp/h
- フ��ルダツリ���: ドライブ列挙、フォルダ遅延展開（TVN_ITEMEXPANDING）、選択でナビゲート
- ファイルリスト: フォルダ読み込み（FindFirstFile）、画像フィ���タ、ListView表示、ダブルクリックで開く
- ナビゲーション: NavigateTo（フォルダ/画像判定）、戻る/進む/上へ、履歴スタック
- ビュー��ー拡張:
  - ホイール → ページめくり、Ctrl+ホイール → ズーム（×1.1/÷1.1）
  - ドラッグでパン（画像がビューアーより大きい場合のみ）
  - スケールモード: FitWindow/FitWidth/FitHeight/Original
  - D&Dもフォルダ/画像ナビゲーション対応に変更
- ツールバーボタン全接続: ページ送り��ズーム、フィットモード、ナビバー
- 対応拡張子: jpg/jpeg/png/bmp/gif/webp/avif/tiff/ico（leeyez_kai準拠）

## 2026-04-04: 見開き表示 + 書庫対応 + ブレッドクラム
- 見開き表示:
  - 2枚の画像を左右に隙間なく中央配置（PaintSpread）
  - 3モード: 自動（taureader互換判定）/ 単独 / 強制見開き
  - RTL（右綴じ）対応、ビューアーツールバーにA/1/2/→ボタン
  - ページ送りステップが見開き時は2に
- 書庫対応（archive.cpp/h）:
  - 7z.dll を LoadLibrary + GetProcAddress で直接使用（IInArchive COM）
  - 対応形式: zip/7z/rar/cbz/cbr/cb7
  - メモリ展開: ISequentialOutStream → std::vector<BYTE>
  - 書庫内パス形式: "archive.zip!folder/image.jpg"
  - decoder.cpp に DecodeImageFromMemory 追加（WIC CreateStream）
  - nav.cpp がフォルダ/書庫/書庫内画像を自動判定してナビゲート
  - 7z.dll 探索: exe同ディレクトリ → C:\Program Files\7-Zip\7z.dll
- ブレッドクラム（addressbar.cpp改善）:
  - パスを "> " 区切りで表示するStatic
  - クリックでEdit切替（直接パス入力可能）
  - Enter → ナビゲート、Esc → ブレッドクラムに戻る
  - サブクラス化でキー入力制御

## 2026-04-06: 画像切替・表示の高速化（計画#4完了）
- GetImageSize キャッシュをプリフェッチに統合
  - g_sizeCache に std::mutex 追加（スレッドセーフ化）
  - CacheImageSize() を viewer.h/cpp に公開
  - PrefetchWorker でデコード完了時に画像サイズをキャッシュに先読み
  - → ShouldShowSpread() での WIC デコーダ再オープンが不要に（20-60ms → 0ms）
- 既実装の高速化（前セッション）:
  - 見開き判定結果メモ化（g_spreadCache）
  - 書庫mutex改善（UI=lock_guard即座、worker=try_lock待たない）
  - プリフェッチ次ページ最優先投入
  - アニメーション判定の拡張子フィルタ（.gif/.webp以外スキップ）

## 2026-04-06: 全体最適化 (12件実装)
### 高優先度
- **#1** GoToFile() の重複線形探索統合 (nav.cpp): fileItems の2回O(n)探索→1回に
- **#2** viewableFiles O(1)検索化: NavState に viewableFileIndex 追加、filelist/nav で構築
- **#3** cache.cpp shared_mutex化: CacheGet を shared_lock（読み取り並行）、CachePut/Clear を unique_lock
- **#4** WebP magic byte チェック修正 (decoder.cpp): RIFF 4バイト→RIFF....WEBP 12バイト
- **#5** media WM_TIMER 最適化: 再生位置変化時のみ InvalidateRect

### 中優先度
- **#6** LayoutChildren() DPIキャッシュ (window.cpp): DPI変更時のみ再計算
- **#8** サムネイル生成バックグラウンド化 (filelist.cpp): UIスレッドブロック解消、WM_THUMB_DONE で差し替え
- **#10** UpdateStatusBar パート幅キャッシュ (statusbar.cpp): totalW変更時のみSB_SETPARTS

### 低優先度
- **#11** decoder.cpp 重複コード削減: LoadFirstFrame() 共通関数抽出
- **#12** prefetch.cpp memory_order最適化: relaxed/release に変更
- **#13** fswatcher.cpp バッファ 4KB→16KB に拡大
- **#14** media.cpp GDIブラシリーク防止: MediaShutdown() で DeleteObject()

### スキップ
- #7 (LoadSettings既にキャッシュ済み), #9 (SHGetFileInfo既にキャッシュ済み), #15 (コスト対効果低)

## 2026-04-06: ツリービューアイコンキャッシュのディスク永続化
- **問題**: 起動時に InitFolderTree() で SHGetFileInfoW を20-30回同期呼び出し → 6秒の遅延
- **原因**: g_iconIndexCache がメモリキャッシュのみで、起動のたびに全ミス
- **修正** (tree.cpp):
  - LoadIconCache(): icon_index.cache から TSV 形式でキャッシュ復元
  - SaveIconCache(): g_iconCacheDirty フラグで変更時のみディスク保存
  - InitFolderTree() の最初でロード、最後と ExpandTreeNode() 後にセーブ
  - 効果: 2回目以降の起動で SHGetFileInfoW をスキップ → 6秒→ほぼ0秒

## 2026-04-06: 追加最適化 (9件)
### 高優先度
- **#1** GoToFile の書庫モード探索 O(1)化 (nav.cpp): fileItems[index]で直接取得
- **#2** プリフェッチで既キャッシュをスキップ (prefetch.cpp): CacheGet()で事前チェック
- **#3** GetCachedArchive のキャッシュヒット時の無駄な SaveEntryCache 削除 (archive.cpp)

### 中優先度
- **#4** CacheGet の二重ロック→単一排他ロックに簡素化 (cache.cpp)
- **#5** サムネイルリサイズ補間: scale<=0.5でFant使用 (filelist.cpp)
- **#6** HasSubfolders のディスク永続化 (tree.cpp): subfolders.cache に保存/復元
- **#7** NormalizePath の in-place 版追加 (archive.cpp): コピー削減

### 低優先度
- **#8** SelectTreePath のルート探索で tp 再計算を削除 (tree.cpp)
- **#9** g_sizeCache の500超過時: 半分線形削除→clear()に簡素化 (viewer.cpp)

## 2026-04-06: 画像切替の最高速化 (5件)
- **#1** ホイール/キー連続入力のデバウンス (viewer.cpp): 30msタイマーで中間フレームスキップ
- **#2** 見開き判定のフォールバック (viewer.cpp): GetImageSize キャッシュミス時にWICを開かず即false→UIブロック回避
- **#3** 書庫見開きの非同期化 (nav.cpp): 2枚目がキャッシュミスなら1枚目のみ即表示→2枚目はプリフェッチに委譲
- **#4** fileItems逆引き O(1)化 (nav.cpp, filelist.cpp, app.h): fileItemIndex追加で線形探索を排除
- **#5** 書庫モード時プリフェッチ数1.5倍 (prefetch.cpp): 書庫は展開コスト高いので先読み増加

## 2026-04-06: ECCレビュー指摘事項の修正 (10件)
### CRITICAL (6件)
- **C1** CacheGet を ComPtr返しに変更 (cache.cpp/h): use-after-free 防止、ロック保持中にAddRef
- **C2** 書庫エントリのパストラバーサル検証 (archive.cpp): IsValidEntryPath()で`../`、絶対パスを拒否
- **C3** メモリ展開サイズ上限256MB (archive.cpp): MemoryOutStream::WriteでE_OUTOFMEMORY返却
- **C4** DLL検索パス制限 (media.cpp): カレントDir検索のフォールバックLoadLibraryを削除
- **C5** PostMessage失敗時のIWICBitmapリーク防止 (prefetch.cpp): 失敗時にRelease()
- **C6** PrefetchCancel: WaitForThreadpoolWorkCallbacks(TRUE)で完了待ち (prefetch.cpp)

## 2026-04-07: window.cpp 分割リファクタリング
- window.cpp（約2830行）を4つのファイルに分割
  - **command.cpp/h**: HandleCommand, HandleKeyDown（コマンド/キーボードショートカット処理）
  - **hover_preview.cpp/h**: ホバープレビュー関連（キャッシュ、非同期デコード、ウィンドウ管理）
  - **context_menu.cpp/h**: コンテキストメニュー（ShowFileContextMenu, ShowContextMenu, CopyToClipboard, CopyImageToClipboard, ShowInExplorer, ShowInputDialog）
  - **viewer_toolbar.cpp/h**: ビューアーツールバー（CreateViewerToolbars, UpdateViewerToolbarState, LayoutViewerToolbarLabels, UpdatePageCounter, UpdateZoomLabel）
- window.cppは約1520行 → 約790行に削減
- 設計判断: 機能を変えずコードの移動のみ。ToggleFullscreenはwindow.cppに残してextern公開（全画面切り替えはレイアウトに密結合のため）
- context_menu.cppのToggleFullscreenはWM_TOGGLE_FULLSCREENメッセージ経由で呼び出し（循環依存回避）

## 2026-04-07: nav.cpp / viewer.cpp リファクタリング (Step 4-7)

### Step 4: nav.cpp のビューア操作を viewer.cpp に委譲
- ViewerSetBitmap() / ViewerResetView() を viewer.cpp に追加
- nav.cpp の ShowArchiveImage() 内の直接操作を ViewerSetBitmap() 呼び出しに置換
- GoToFile() 内の zoom/scroll リセットを ViewerResetView() に置換
- 設計判断: ビューア状態の操作を viewer.cpp に集約し、nav.cpp からの直接参照を削減

### Step 5: NavigateOptions 構造体
- app.h に NavigateOptions 構造体追加（updateHistory, syncTreeSelection）
- NavigateTo のシグネチャを NavigateOptions 引数に変更（デフォルト引数付き）
- NavigateBack/NavigateForward/ドロップダウン: `{ false, true }` で履歴更新なし
- ツリー選択からの NavigateTo: `{ true, false }` でツリー同期なし
- app.h から skipHistoryUpdate / skipTreeSelect を削除（全参照を置換済み）
- 設計判断: bool フラグの set/reset パターンは例外安全でない。構造体引数で状態汚染を排除

### Step 6: GoToFile() の分解
- 約180行の GoToFile() を4つのサブ関数に分解:
  - ResolveIndex(): ループナビゲーション判定
  - PlayMediaFile(): メディアファイル再生
  - DisplayImageFile(): 見開き判定 + 画像表示
  - SyncListViewAndStatus(): ListView選択同期 + ステータスバー + ツールバー + タイトルバー更新
- GoToFile() 本体は約15行に簡素化

### Step 7: ビルド改善
- CMakeLists.txt に PCH（プリコンパイル済みヘッダー）追加: `target_precompile_headers(karikari PRIVATE src/app.h)`
- app.h に IDM_HIST_DROPDOWN_BACK / IDM_HIST_DROPDOWN_FWD 定数追加
- window.cpp のマジックナンバー 2000/3000 を定数に置換

### HIGH (4件)
- **H1** DWORDオーバーフロー防止 (decoder.cpp): size>MAXDWORD時にE_INVALIDARG
- **H2** wrapNavigation設定の即時反映 (nav.cpp): NavResetSettings()追加、設定変更後に呼び出し
- **H3** デバイスロスト回復後の画像再表示 (viewer.cpp): GoToFile(currentIndex)で再デコード
- **H4** WM_PREFETCH_DONEのindex範囲チェック (window.cpp): 既に実装済みを確認

## 2026-04-07: パフォーマンス最適化（機能変更なし）
- **A-1** SplitArchivePath の I/O 除去 (archive.cpp): GetFileAttributesW を削除し、拡張子チェック（IsArchiveFile）による純粋な文字列操作のみに変更。ファイルシステムアクセスを完全排除
- **A-2** StreamCacheGet のゼロコピー化 (stream_cache.cpp/h): 戻り値を `std::shared_ptr<const std::vector<BYTE>>` に変更。内部キャッシュも shared_ptr で保持し、呼び出し元（nav.cpp, prefetch.cpp, viewer.cpp, hover_preview.cpp）でフルコピーを排除
- **A-3** CacheGet/CacheContains のロック最適化 (cache.cpp/h): shared_mutex → mutex に変更（shared_lock 未使用のためオーバーヘッド削減）。CacheContains 関数追加（LRU更新なし、存在チェックのみ）。prefetch.cpp のキャッシュ存在チェックを CacheContains に置換
- **A-4** 設定キャッシュ導入 (settings.cpp/h): GetCachedSettings() で設定をメモリキャッシュ。SaveSettings 時に自動無効化。nav.cpp の ResolveIndex、prefetch.cpp の PrefetchStart、NavResetSettings から InvalidateSettingsCache を呼び出し

## 2026-04-07: コード品質改善（機能変更なし）
- **B-1** ToLowerW 関数化 (utils.h): `for (auto& c : key) c = towlower(c);` パターンを `ToLowerW()` に統合。filelist.cpp(6箇所), nav.cpp(5箇所), window.cpp(2箇所) を置換
- **B-2** SetMainTitle 関数化 (window.cpp/h): `L"karikari - " + path` + `SetWindowTextW` パターンを `SetMainTitle()` に統合。nav.cpp の3箇所を置換
- **B-3** IsViewableFile 統合 (filelist.cpp/h): `IsImageFile || IsArchiveFile || IsMediaFile` パターンを `IsViewableFile()` に統合。filelist.cpp の `IsSupportedFile` で使用
- **B-4** デッドコード削除: `ListArchiveEntries` (archive.cpp/h)、`PrefetchInit` (prefetch.cpp/h) を削除。プロジェクト全体で呼び出しなしを確認済み
- **B-5** g_sizeCache のLRU改善 (viewer.cpp): 500超過で全クリア → 1000超過で先頭500エントリを削除に変更。キャッシュの有効活用度向上
- **B-6** タイトルバー文字列構築最適化 (nav.cpp): SyncListViewAndStatus 内の std::wstring 連結を swprintf_s に置換。ヒープアロケーション削減

## 2026-04-07: D2D 1.0 → D2D 1.1 移行 + 画像デコード最適化
- **D2D 1.1 移行**: ID2D1HwndRenderTarget → ID2D1DeviceContext + IDXGISwapChain1
  - app.h: ViewerState を D2D 1.1 構造に変更（d2dFactory→ID2D1Factory1, deviceContext, d3dDevice, swapChain, backBuffer）
  - decoder.cpp: InitD2D() を D3D11 + DXGI + D2D 1.1 DeviceContext ベースに完全書き換え。WARPフォールバック付き
  - viewer.cpp: CreateViewerRenderTarget() をスワップチェーンベースに変更。WM_SIZE でスワップチェーンリサイズ。EndDraw後にPresent追加。デバイスロスト時にスワップチェーンも再作成
  - CMakeLists.txt: d3d11, dxgi をリンクライブラリに追加
  - 全ファイル（viewer.cpp, nav.cpp, window.cpp）の renderTarget 参照を deviceContext に置換
- **画像デコード最適化**:
  - DecodeMemoryToWicBitmap にマジックバイト判定追加（JPEG/PNG/WebP）→ コーデック検索スキップ
  - cache.cpp: EstimateBitmapSize を GetSize() → GetPixelSize() に変更（DPI非依存の正確なサイズ計算）
- **プリフェッチ修正**:
  - PrefetchCancel: WaitForThreadpoolWorkCallbacks(TRUE) → FALSE に変更（g_cancelFlagによる自然キャンセルで安全）
- **設計判断**:
  - ID2D1DeviceContext は ID2D1RenderTarget を継承するため、既存の描画コード（DrawBitmap, CreateBitmapFromWicBitmap等）は変更不要
  - D2D 1.1 DeviceContext経由でWICデコードすることで、内部的にYCbCr最適化パスが有効化される
  - ID2D1ImageSourceFromWic の本格利用は描画パス変更が大きいため見送り、DeviceContext移行による暗黙的最適化に任せる

## 2026-04-07: 3件の最適化（非同期デコード安全性・VSync・サムネイル並列度）
- **WM_ASYNC_DECODE_DONE をパスベースに変更** (viewer.h/cpp, window.cpp):
  - AsyncDecodeDoneMsg 構造体を導入し、ワーカーからパス・世代番号・WICBitmapをまとめて PostMessage で送信
  - 旧実装では g_app.nav.currentPath をキャッシュキーに使っていたため、高速ページ送り時にパスと画像が不整合になるリスクがあった
  - 構造体でパスを渡すことで、キャッシュキーとcurrentPathの両方が正しいデータに基づくようになった
- **Present のVSync条件分岐** (viewer.cpp):
  - 静止画表示時は Present(0,0) でVSyncなし即時表示、アニメーション時のみ Present(1,0)
  - 静止画切替の体感レイテンシ削減（1フレーム分≒16ms の待ち時間を排除）
- **サムネイルバッチサイズ拡大** (filelist.cpp):
  - kBatchSize を 4 → 12 に拡大。スレッドプールの並列度を活用してサムネイル生成を高速化

## 2026-04-07: 書庫オープン処理の非同期化
- **変更内容**: NavigateTo の IsArchiveFile 分岐で OpenArchiveAndGetEntries をバックグラウンドスレッド（スレッドプール）で実行するように変更
- **修正ファイル**: nav.cpp, nav.h, app.h, window.cpp
- **設計判断**:
  - 世代番号（g_archiveLoadGeneration）で古い結果を破棄。連続して書庫を切り替えた場合の競合を防止
  - UI即時更新（「読み込み中...」表示）で体感速度向上
  - 完了後は WM_ARCHIVE_LOADED カスタムメッセージでUIスレッドに結果を返却
  - SplitArchivePath 分岐（書庫内パス指定で開く場合）は同期のまま残した。既に書庫が開かれているケースが多く高速なため
  - ArchiveLoadResult 構造体を nav.h に定義（window.cpp で delete するため完全な型定義が必要）

## 2026-04-07: archive.cpp 3件の最適化
- **#1** MemoryOutStream の reserve 追加: ExtractToMemory / ExtractBatchToMemory で展開先バッファに entryList の既知サイズで事前 reserve。再アロケーション削減
- **#2** CreateFileW に FILE_FLAG_SEQUENTIAL_SCAN 追加: GetCachedArchive の tryOpen ラムダと IsRar5File の両方。OSのリードアヘッド最適化を有効化
- **#3** エントリディスクキャッシュを複数書庫対応: GetEntryCachePath が書庫パスのハッシュ値でファイル名を決定（arc_cache_{hash}.dat）。従来は archive_entries.cache 1ファイルに最後の1書庫分のみだったため、複数書庫を切り替えるとキャッシュミスが多発していた

## 2026-04-07: 見開き表示の非同期デコード改善
- **問題**: ShouldShowSpreadがtrueでも2枚目がキャッシュにない場合、1枚目のみ単独表示されていた
- **解決**: ViewerLoadSpreadAsync を新設。2枚ともスレッドプールで非同期デコードし、完了後にUIスレッドで見開き表示
- **変更ファイル**: app.h, viewer.h, viewer.cpp, nav.cpp, window.cpp
- **設計判断**:
  - ViewerLoadImageAsync と同じパターン（g_asyncDecodeGeneration による世代管理、WM_ASYNC_SPREAD_DONE メッセージ）
  - 書庫内・通常ファイル両方に対応。書庫内はStreamCache経由でExtractToMemory
  - 片方だけデコード成功した場合は単独表示にフォールバック
- **追加改善**: ShouldShowSpread の表紙単独表示を settings.spreadFirstSingle 設定に依存するよう変更（従来はindex==0で無条件単独）

## 2026-04-07: プリフェッチ動的調整 + 書庫バッチ展開非同期化
- **プリフェッチ数の動的調整** (nav.cpp, prefetch.cpp):
  - GoToFile() でページ送り間隔を GetTickCount64() で計測。200ms未満なら g_scrollSpeed=1（高速）
  - PrefetchStart() で高速スクロール時にプリフェッチ数を2倍に増加
  - 設計判断: 高速ページ送り時はキャッシュ消費が激しいため先読み枚数を増やして追いつく
- **書庫バッチ展開の非同期化** (prefetch.cpp):
  - ExtractBatchToMemory がUIスレッドで同期実行されていた問題を解消
  - バッチ展開+デコードを1つのスレッドプールワーカーにまとめてバックグラウンド実行
  - BatchPrefetchCtx 構造体でパスをUIスレッドでコピーし、ワーカーに渡す（viewableFiles への非同期アクセス回避）
  - 世代番号チェックで古いワーカーを早期中断

## 2026-04-13: AnimState構造体への移行（viewer.cpp）
- **AnimState対応の完全移行**: ViewerStateの旧フィールド（animType, webpDecoder, gifDecoder等）をAnimState構造体（anim1, anim2）に統一
  - WebPDecodeNextFrame() を新規関数として抽出（WM_TIMERから分離）
  - TryLoadWebPAnimation(), TryLoadGifAnimation(), TryLoadAnimation() を AnimState引数対応に変更
  - ViewerStopAnimation() を AnimStateReset() ベースに簡素化
  - WM_TIMERハンドラをデュアルアニメ対応に全面書き換え（elapsed/nextDelayベースのタイミング制御）
  - ViewerLoadImage(), ViewerLoadImageAsync() で anim1 + lastAnimTick を使用
  - ViewerShowSpread() でデュアルアニメ対応（anim1=bitmap, anim2=bitmap2）
  - ViewerLoadSpreadAsync() でアニメ拡張子検出時に同期フォールバック
- 設計判断: 見開きアニメ（GIF+GIF等）を将来的にサポートするためのデュアルAnimState設計

## 2026-04-13: 設定変更の即時反映（再起動不要化）
- **変更内容**: 言語・フォントサイズ・サムネイルサイズ・プレビューサイズの変更を自動再起動なしで即時反映
- **変更ファイル**: window.h/cpp, filelist.h/cpp, hover_preview.h/cpp, settings.cpp
- **実装詳細**:
  - `ApplyFontSize()`: グローバルフォント(g_uiFont/g_uiFontBold)を作成し、全UIコントロールにWM_SETFONT送信。アイコンフォント(Segoe Fluent Icons)は対象外
  - `RebuildUI()`: ツリー再構築（モード別）+ ファイルリスト再描画 + レイアウト更新 + 全体再描画
  - `ApplyThumbnailSize()`: g_thumbSize更新、グリッドモード時はSwitchToGridView()で再構築
  - `ApplyPreviewSize()`: g_previewSize更新（次回ホバー時に反映）
  - WM_CREATE内のフォント統一処理をApplyFontSize()呼び出しに置換
  - settings.cpp のOKハンドラからCreateProcessW/ExitProcess（自動再起動）を完全削除
- **設計判断**: 再起動は不要な変更にまでCreateProcess/ExitProcessを使っていたのを解消。フォントはグローバル変数で管理し、初回起動時と設定変更時の両方で使用

## 2026-04-13: キーバインドシステム実装（HandleKeyDown テーブル駆動化）
- **変更内容**: HandleKeyDown のハードコードされたキー判定を、キーバインドテーブル参照方式に全面書き換え
- **変更ファイル**: settings.h, settings.cpp, command.cpp
- **実装詳細**:
  - `FindAction()` 関数追加（settings.h/cpp）: キーバインドテーブルを検索しアクション名を返す
  - `ExecuteAction()` 関数追加（command.cpp）: アクション名に基づいてコマンドを実行するディスパッチャ
  - `HandleKeyDown()` を全面書き換え: テキスト入力チェック後、FindAction→ExecuteActionの2段構成に簡素化
  - InitDefaultKeyBindings に9個の新アクション追加: bookshelf, history, list_view, grid_view, hover_preview, settings, view_cycle, bind_ltr, bind_rtl
- **設計判断**: キーバインドをテーブル駆動にすることで、設定画面でのカスタマイズが実際に反映されるようになった。従来はInitDefaultKeyBindingsでテーブルを定義していたが、HandleKeyDownがハードコードのままだったため設定変更が無視されていた

## 2026-04-13: i18n対応拡張 — ハードコード日本語テキストの国際化
- i18n.cppに全12言語テーブルへ27個の新キーを追加（ctx.addshelf, sort.asc, ui.clearall, drive.network, media.loop, dlg.bookshelfclear, group.today 等）
- context_menu.cpp: 本棚関連メニュー項目5箇所をI18nGet()に置換
- command.cpp: ソートメニュー7項目 + 本棚全削除ダイアログをI18nGet()に置換
- window.cpp: 全削除ボタン2箇所、フィルタープレースホルダ2箇所、カラムヘッダー4箇所、履歴グループ名5箇所、本棚コンテキストメニュー2箇所、履歴削除ダイアログ1箇所をI18nGet()に置換
- tree.cpp: ドライブ種別表示名4箇所をI18nGet()に置換
- media.cpp: ツールチップ2箇所をI18nGet()に置換、i18n.hインクルード追加
- filelist.cpp: SwitchToListView内カラムヘッダー4箇所をI18nGet()に置換
- **設計判断**: 既存のI18nGet()パターンに統一。文字列連結が必要なドライブ名は `I18nGet() + L" ("` の形式で対応

## 2026-04-13: 設定ダイアログ i18n対応
- i18n.cpp: 全12言語テーブルに設定ダイアログ用キー27個を追加（settings.tab.general, settings.tab.shortcuts, settings.nav, settings.wrap, settings.spreadfirst, settings.fileload, settings.recursive, settings.media, settings.autoplay, settings.perf, settings.cache, settings.display, settings.threshold, settings.thumbsize, settings.previewsize, settings.fontsize, settings.action, settings.key, settings.addkey, settings.removekey, settings.resetkeys, settings.resetall, settings.ok, settings.cancel, settings.resetconfirm, settings.keycapture, settings.keyprompt）
- settings.cpp: ハードコード日本語テキスト全箇所をI18nGet()に置換（タブ名、セクションラベル、チェックボックス、エディットラベル、ListView列ヘッダー、ボタンテキスト、MessageBox、KeyCaptureダイアログ）
- i18n.hは既にインクルード済みであることを確認

## 2026-04-13: ヘルプダイアログ i18n対応
- i18n.cpp: 全12言語テーブルにヘルプダイアログ用キー21個を追加（help.title, help.tab.basic, help.tab.view, help.tab.tree, help.tab.file, help.tab.settings, help.tab.about, help.version, help.subtitle, help.authorlabel, help.authorname, help.desclabel, help.desc1, help.desc2, help.close, help.text.basic, help.text.view, help.text.tree, help.text.file, help.text.settings）
- help.text.* は5タブ分の長文テキスト（\r\n改行付き）を各言語で翻訳
- help.cpp: g_helpTexts[] と g_tabNames[] の静的配列を削除し、i18nキー配列（g_helpTextKeys[], g_tabKeys[]）に置換
- help.cpp: ダイアログタイトル、タブ名、Editコントロールテキスト、Aboutタブ全テキスト、閉じるボタンをI18nGet()に置換
- help.cpp: i18n.hインクルード追加
- **設計判断**: g_helpTexts は static const wchar_t* 配列だったため、I18nGet()の戻り値（std::wstring参照）のライフタイム問題を回避するため、CreateWindowExWでは空文字列で作成し、SetWindowTextW()で後からI18nGet()の結果を設定

## 2026-04-13: コードレビュー指摘修正（セキュリティ・スレッド安全性・品質改善）
- **CRITICAL**: media.cpp MFCallback::Invoke でg_mfSessionをローカルコピーしてからnullチェック（MFワーカースレッドとUIスレッドの競合防止）
- **CRITICAL**: prefetch.cpp PrefetchSizesForSpread でviewableFilesをコンテキストにコピーして渡す（ダングリング参照防止）
- **HIGH**: context_menu.cpp CTX_OPEN_ASSOC を cmd /c start から ShellExecuteExW に変更（コマンドインジェクション防止）
- **HIGH**: context_menu.cpp VBSスクリプトのパスにダブルクォートエスケープ追加（インジェクション防止）
- **HIGH**: context_menu.cpp ShowInExplorer を PIDL方式（SHOpenFolderAndSelectItems）に変更（パスインジェクション防止）
- **HIGH**: media.cpp/nav.cpp 書庫内メディア一時ファイルをMediaStop時に自動削除（g_tempMediaFile管理）
- **HIGH**: viewer.cpp ReadFileToBytes にGetFileSizeExの戻り値チェックと512MBサイズ制限追加
- **MEDIUM**: nav.cpp ApplyArchiveLoadResult と filelist.cpp LoadFolder にClearSpreadCache()追加（書庫/フォルダ切替時の見開きキャッシュクリア）
- **MEDIUM**: settings.cpp g_settingsLoaded を std::atomic<bool> に変更（スレッド安全性）
- **MEDIUM**: viewer.cpp GetTickCount→GetTickCount64、app.h lastAnimTick を DWORD→ULONGLONG（49日オーバーフロー防止）
- **MEDIUM**: window.cpp UpdateSortButtonLabels の未使用変数 names[], keys[] を削除
- **MEDIUM**: nav.cpp ハードコード日本語「書庫を開けません...」「読み込み中...」をI18nGet()に置換。status.loadingキーを全12言語に追加
- **MEDIUM**: archive.cpp ExtractSmart のTOCTOU脆弱性修正（GetTempFileName+MoveFile→CreateFileW(CREATE_NEW)ループ）
- **LOW**: archive.cpp IsValidEntryPath に末尾 /.. \.. チェック追加
- **LOW**: navbar.cpp GetFileSize→GetFileSizeExに変更（サイズチェック追加）
- **LOW**: navbar.cpp IStream生ポインタ→ComPtrに変更（RAII化）
- **LOW**: window.cpp/help.cpp の(LPWSTR)キャストに安全性コメント追加
- **設計判断**: ShellExecuteExWはSEE_MASK_ASYNCOKフラグで非同期実行。SHOpenFolderAndSelectItemsはPIDL方式でファイルパスのメタ文字問題を回避。g_tempMediaFileはstaticではなく外部リンケージにしてnav.cppからextern参照

## 2026-04-16: Google Test 自動テスト導入
- Google Test (v1.15.2) を FetchContent で導入。`BUILD_TESTS=ON` で有効化
- **164テスト、全パス**
- テスト対象モジュール:
  - **utils.h**: EnsureTrailingSlash, StripTrailingSlash, PathBaseName, ToLowerW, HasExtension
  - **JSON解析**: EscapeJsonPath/UnescapeJsonPath（ラウンドトリップ含む）、JsonGetInt/Bool/String/Float/IntArray
  - **archive_utils.h**: IsValidEntryPath（パストラバーサル攻撃16パターン）、NormalizeArchivePath
  - **file_utils.h**: FormatFileSize（境界値テスト）、IsImageFile（全10拡張子）、IsArchiveFile（全6拡張子）
  - **nav_utils.h**: ResolveNavIndex（ラップ有効/無効、エッジケース）
  - **settings**: KeyComboToString、KeyBindingToString、FindAction、InitDefaultKeyBindings
- 新規ヘッダ作成（static関数の抽出）:
  - `src/archive_utils.h`: IsValidEntryPath, NormalizePath を inline 化（セキュリティ上重要なためテスト必須）
  - `src/nav_utils.h`: ResolveNavIndex を純粋関数化（グローバル状態から分離）
  - `src/file_utils.h`: FormatFileSize, IsImageFile, IsArchiveFile を inline 化
- **設計判断**: settings.cpp は依存が重い（i18n, cache, nav等）ため、テスト用にロジックだけ抽出した `tests/settings_testable.cpp` を作成。本体コードの重複ではなくテスト環境の独立性を優先
