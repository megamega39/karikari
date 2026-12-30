#pragma once
#include "app.h"

bool RegisterViewerClass(HINSTANCE hInst);
HWND CreateViewer(HWND parent, HINSTANCE hInst);
void ViewerLoadImage(const std::wstring& path);
void ViewerShowSpread(const std::wstring& path1, const std::wstring& path2);
void ViewerSetScaleMode(ScaleMode mode);
void ViewerSetViewMode(int mode);  // 0=自動, 1=単独, 2=強制見開き
void ViewerToggleBinding();        // RTL切替
void ViewerZoomIn();       // 25%刻み（ボタン用）
void ViewerZoomOut();      // 25%刻み（ボタン用）
void ViewerZoomSmooth(bool zoomIn); // なめらか×1.1/×0.9（ホイール用）
void ViewerStopAnimation();
void ViewerShowCursor();  // 隠しているカーソルを戻す（メニューやジェスチャーの前に）
bool ViewerCanPan();       // 画像が窓より大きく、左ドラッグで動かせる
void ViewerRotateCW();   // 時計回り90度
void ViewerRotateCCW();  // 反時計回り90度
bool ShouldShowSpread(int index);
// 自動モードで、index の見開きを決めるのに、HDD・ネットワーク上の画像の大きさがまだ分からないか。
// 分からない物を need に入れる（入れた物は調べたことにする）。UI スレッドだけ
bool SpreadSizesUnknown(int index, std::vector<std::wstring>& need);
void ClearSpreadCache();
int GetPagesPerView();
int ViewerGetEffectiveZoomPercent();
void PurgeImageSizes(const std::wstring& prefix); // 先頭が一致するパスの画像サイズを忘れる
bool GetCachedImageSize(const std::wstring& path, UINT& w, UINT& h); // 調べ済みの大きさだけを返す（読み込まない）
void CacheImageSize(const std::wstring& path, UINT w, UINT h);
bool IsConfirmedAnimation(const std::wstring& path); // サイズキャッシュでフレーム数>1を確認
bool TryLoadAnimation(const std::wstring& path, AnimState& anim, ComPtr<ID2D1Bitmap>& outBmp);
void ViewerStartAnimationIfNeeded(const std::wstring& path1, const std::wstring& path2 = L"");
void ViewerLoadImageAsync(const std::wstring& path); // 非同期版: キャッシュミス時にUIをブロックしない
int GetAsyncDecodeGeneration(); // 現在の非同期デコード世代番号を返す（古い結果の棄却用）
void InvalidateAsyncDecode();   // 保留中の非同期デコード結果を無効化
void ViewerSetBitmap(ComPtr<ID2D1Bitmap> bmp, const std::wstring& path);
void ViewerResetView();
void ViewerRefine(const std::wstring& path); // 速く読んだページを、裏で普段の細かさで読み直して差し替える
constexpr UINT WM_ASYNC_DECODE_DONE = WM_APP + 9;

struct AsyncDecodeDoneMsg {
    IWICBitmap* wicBmp;
    std::wstring path;
    int generation;
    int error = 0; // LoadError。wicBmp が null のとき有効
    bool reduced = false; // 画面の大きさで速く読んだ（後で細かい絵に差し替える）
};

enum LoadError { LoadFailed = 1, LoadEncrypted = 2 };
void ViewerShowLoadError(const std::wstring& path, int error); // 前の画像を消し、理由を表示する
void ViewerShowMissing(const std::wstring& path); // 前の画像を消し、見つからないことを画面の中央に出す
void ViewerClickZonesChanged();                    // 設定で端のクリックを切り替えた時（オフなら案内を消す）
void ViewerPageGaugeChanged();                    // ページゲージを出せる状態が変わった時（出せなくなったら消す）
void ViewerPageGaugeRefresh();                    // 常に表示の時、ページ・枚数が変わったので描き直す
void ViewerPageGaugeToggleAlways();               // 「常に表示」の切り替え（キー）
bool ViewerPageGaugeAt(POINT screenPt);           // その位置がページゲージの帯の中か（左のジェスチャーにしない）
void ViewerClearMissing();                        // その文字を消す（別の物を開く時）

struct AsyncSpreadDoneMsg {
    IWICBitmap* wicBmp1;
    IWICBitmap* wicBmp2;
    std::wstring path1;
    std::wstring path2;
    int generation;
    int error = 0; // 1枚目が読めなかった理由（LoadError）
};

void ViewerLoadSpreadAsync(const std::wstring& path1, const std::wstring& path2);
void PreloadImageSizes(const std::vector<std::wstring>& paths); // 見開き判定用にサイズを先行取得
