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

// ページ送りの向き。requested は丸める前の番号（端でループしても、進んだ向きのままにするため）
inline int ResolveDirection(int requested, int prev, int last)
{
    if (requested == prev) return last;
    return requested > prev ? 1 : -1;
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

// 一覧の中身が変わったとき、表示中のファイルをどう扱うか
enum class ResyncAction {
    None,      // 何も表示していない
    Keep,      // 表示はそのまま。番号だけ合わせる
    Hidden,    // 絞り込みで隠れた。表示はそのまま
    ShowOther, // ファイルがなくなった。index のファイルを表示する
    Clear,     // 表示できるものがない
};
struct ResyncResult { ResyncAction action; int index; };

// found: 新しい一覧での番号（なければ -1）。inAll: 絞り込み前の一覧にあるか。prev: 変わる前の番号
inline ResyncResult ResolveResync(bool showing, int found, bool inAll, int prev, int total)
{
    if (!showing) return { ResyncAction::None, -1 };
    if (found >= 0) return { ResyncAction::Keep, found };
    if (inAll) return { ResyncAction::Hidden, -1 };
    if (total <= 0) return { ResyncAction::Clear, -1 };
    const int i = prev < 0 ? 0 : (prev < total ? prev : total - 1);
    return { ResyncAction::ShowOther, i };
}

// 前の画面の先頭番号を決める。pagesAt(i) は i から始まる画面の枚数（1 or 2）。
// recorded は進んできた記録（なければ -1）。先頭では -1 を返す（ループは呼び出し側で解決）
template <typename PagesAt>
int ResolvePrevIndex(int current, int recorded, PagesAt pagesAt)
{
    if (current <= 0) return -1;
    // 記録は、今の位置にちょうどつながる場合だけ使う
    if (recorded >= 0 && recorded < current && recorded + pagesAt(recorded) == current) return recorded;
    // 2つ前からの組が見開きなら2つ、そうでなければ1つ戻る（間の画像を飛ばさない）
    if (current >= 2 && pagesAt(current - 2) == 2) return current - 2;
    return current - 1;
}
