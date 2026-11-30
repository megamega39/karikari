#pragma once
#include <string>
#include <unordered_map>

// ナビゲーションインデックス解決（ループ設定を引数で受け取る純粋関数版）
inline int ResolveNavIndex(int index, int total, bool wrap)
{
    if (total <= 0) return -1;
    if (wrap)
    {
        if (index < 0) index = total - 1;
        if (index >= total) index = 0;
    }
    else
    {
        if (index < 0 || index >= total) return -1;
    }
    return index;
}

// 再開するページの番号を決める。lowerPath は小文字化済みの画像パス。
// 画像が一覧にあればその番号、なければ範囲内の resumeIndex、どちらもなければ -1
inline int ResolveResumeIndex(const std::unordered_map<std::wstring, int>& index, int total,
                              const std::wstring& lowerPath, int resumeIndex)
{
    if (!lowerPath.empty())
    {
        auto it = index.find(lowerPath);
        if (it != index.end() && it->second >= 0 && it->second < total) return it->second;
    }
    return (resumeIndex >= 0 && resumeIndex < total) ? resumeIndex : -1;
}
