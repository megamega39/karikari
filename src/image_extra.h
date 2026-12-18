#pragma once
// WIC では読めない画像（SVG・PSD）の入口。表示・先読み・サムネイル・ホバー・コピーはここを通す
#include <windows.h>
#include <wincodec.h>
#include <string>
#include <vector>

enum class ExtraPurpose
{
    View,     // 表示（箱＝画面の大きさ。SVG は箱に収まる大きさ、PSD は今の画像と同じ DecodeSize）
    Thumb,    // サムネイル・ホバー（箱に収まる大きさ。PSD は大きくはしない）
    Original, // 元の大きさ（コピー）
};

bool IsExtraImagePath(const std::wstring& path);        // .svg .psd .psb
bool IsExtraImageData(const BYTE* data, size_t size);   // 中身で見分ける（書庫の中など）
// ファイル、または書庫の中（path は 書庫|中のパス）のバイトを読む
bool ReadExtraImageBytes(const std::wstring& path, std::vector<BYTE>& out);
// 元の大きさ。ファイルの PSD は頭だけ読む
bool GetExtraImageSize(const BYTE* data, size_t size, UINT& w, UINT& h);
bool GetExtraImageFileSize(const std::wstring& path, UINT& w, UINT& h);
// PBGRA の WIC ビットマップにする。DPI は「96×作った幅÷元の幅」（GetOriginalSize で元の大きさに戻せる）。
// bgColor（0xRRGGBBAA）が 0 でなければ、透明の所をその色で塗る
HRESULT DecodeExtraToWic(const BYTE* data, size_t size, IWICImagingFactory* factory, ExtraPurpose purpose,
                         UINT boxW, UINT boxH, UINT32 bgColor, IWICBitmap** ppBitmap);
