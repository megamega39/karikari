#pragma once
#include <string>
#include <shlwapi.h>

// 画像拡張子リスト
inline const wchar_t* const kImageExts[] = {
    L".jpg", L".jpeg", L".png", L".bmp", L".gif",
    L".webp", L".avif", L".tiff", L".tif", L".ico",
    L".jfif", L".jxl", L".heic", L".heif", // JPEG XL・HEIC は Windows の画像拡張機能が入っていれば読める
    L".jpe", L".jif", L".dib", // JPEG・BMP の別の拡張子（WIC は中身で形式を決める）
    L".svg", L".psd", L".psb", // WIC では読めない。image_extra.cpp（SVG は lunasvg、PSD は完成した絵を自分で読む）
};

// 書庫拡張子リスト
inline const wchar_t* const kArchiveExts[] = {
    L".zip", L".7z", L".rar", L".cbz", L".cbr", L".cb7", L".pdf", L".tar", L".cbt", L".lzh", L".lha", L".epub",
    // 圧縮しただけの入れ物（tar.gz などは中の tar が 1 つ並ぶ。archive_utils.h StreamEntryName）
    L".gz", L".tgz", L".bz2", L".tbz2", L".tbz", L".xz", L".txz",
};

// 動画・音声の拡張子リスト
inline const wchar_t* const kVideoExts[] = {
    L".mp4", L".mkv", L".avi", L".mov", L".wmv", L".webm", L".flv", L".m4v", L".ts", L".mpg",
    L".mpeg", L".m2ts", L".3gp"
};
inline const wchar_t* const kAudioExts[] = {
    L".mp3", L".wav", L".ogg", L".flac", L".m4a", L".aac", L".wma", L".opus"
};

// 親フォルダ（長さの制限なし）。ドライブ直下と \\名前（NAS・パソコン）はそのまま返す
inline std::wstring ParentPath(const std::wstring& path)
{
    const size_t pos = path.find_last_of(L'\\');
    if (pos == std::wstring::npos) return (path.size() >= 2 && path[1] == L':') ? path : std::wstring();
    if (pos == 2 && path[1] == L':') return path.substr(0, 3);
    if (pos == 1 && path[0] == L'\\') return path;
    return path.substr(0, pos);
}

inline std::wstring WindowText(HWND hwnd)
{
    std::wstring text(GetWindowTextLengthW(hwnd), L'\0');
    text.resize(GetWindowTextW(hwnd, text.data(), (int)text.size() + 1));
    return text;
}

// 拡張子チェック汎用テンプレート（utils.h と同一）
template<size_t N>
bool HasExtensionCheck(const std::wstring& path, const wchar_t* const (&exts)[N]) {
    const wchar_t* ext = PathFindExtensionW(path.c_str());
    if (!ext || !*ext) return false;
    for (auto e : exts)
        if (_wcsicmp(ext, e) == 0) return true;
    return false;
}

inline bool IsImageFileCheck(const std::wstring& path)
{
    return HasExtensionCheck(path, kImageExts);
}

inline bool IsArchiveFileCheck(const std::wstring& path)
{
    return HasExtensionCheck(path, kArchiveExts);
}

// EPUB（中身は ZIP。ページは中に書かれた順。epub.h）
inline bool IsEpubFileCheck(const std::wstring& path)
{
    static const wchar_t* const exts[] = { L".epub" };
    return HasExtensionCheck(path, exts);
}

// ファイルサイズフォーマット
inline std::wstring FormatFileSizeUtil(ULONGLONG size)
{
    wchar_t buf[64];
    if (size < 1024)
        swprintf_s(buf, 64, L"%llu B", size);
    else if (size < 1024 * 1024)
        swprintf_s(buf, 64, L"%.1f KB", size / 1024.0);
    else if (size < 1024ULL * 1024 * 1024)
        swprintf_s(buf, 64, L"%.1f MB", size / (1024.0 * 1024.0));
    else
        swprintf_s(buf, 64, L"%.1f GB", size / (1024.0 * 1024.0 * 1024.0));
    return buf;
}
