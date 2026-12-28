#pragma once
// 5 段階の星の判断
#include "bookshelf.h"
#include "stars_format.h"
#include <algorithm>

constexpr int kMaxRating = 5;

inline std::wstring RatingText(int rating) { return std::wstring((size_t)std::clamp(rating, 0, kMaxRating), L'★'); }

// 横に並んだ 5 つの星の、x の所の星（1〜5）。はみ出した所は端の星
inline int StarAt(int x, int left, int starW)
{
    return starW <= 0 ? 1 : std::clamp(x < left ? 1 : (x - left) / starW + 1, 1, kMaxRating);
}

// === ★画面の段（本棚の棚と同じ形で見せる。棚の id は stars:5 〜 stars:0。0 = 未評価） ===
inline std::wstring StarShelfId(int rating) { return L"stars:" + std::to_wstring(rating); }
inline int StarShelfRating(const std::wstring& id) // 段の id でなければ -1
{
    for (int r = 0; r <= kMaxRating; r++) if (id == StarShelfId(r)) return r;
    return -1;
}

// === ★画面の段の開け閉め（設定 starFolded。段 r のビット = 畳んでいる。0 = 未評価） ===
constexpr int kStarFoldAll = (1 << (kMaxRating + 1)) - 1;
inline bool IsStarFolded(int folded, int rating) { return (folded >> rating) & 1; }
inline int SetStarFolded(int folded, int rating, bool fold) { return (fold ? folded | (1 << rating) : folded & ~(1 << rating)) & kStarFoldAll; }

// === 前の形からの移し替え ===
// 試作の版で、星を入れていた本棚の棚（id が rating-1〜rating-5）なら 1〜5、ふつうの棚なら 0
inline int RatingOfShelfId(const std::wstring& id)
{
    for (int r = 1; r <= kMaxRating; r++)
        if (id == L"rating-" + std::to_wstring(r)) return r;
    return 0;
}

// ★のカテゴリーは、中身ごと同じ名前の棚に写す（★は未評価のまま残る。書庫の中の物は棚に入れられないので★だけ）。
// 同じ名前の棚があればそこへ足す（途中で落ちて、やり直しても増えない）。本棚の星の棚は、★に移して消す
template <typename MakeEntry>
inline void MigrateToRatings(StarsData& stars, std::vector<BookshelfCategory>& shelves, MakeEntry makeEntry)
{
    auto same = [](const std::wstring& a, const std::wstring& b) { return _wcsicmp(a.c_str(), b.c_str()) == 0; };
    for (const auto& c : stars.categories)
    {
        auto shelf = std::find_if(shelves.begin(), shelves.end(), [&](const BookshelfCategory& s) {
            return s.name == c.name && s.source.empty() && !RatingOfShelfId(s.id); });
        if (shelf == shelves.end()) shelf = shelves.insert(shelves.end(), { L"star-" + c.id, c.name, {}, L"" });
        for (const auto& e : stars.items)
            if (e.cat == c.id && e.path.find(kArchiveSep) == std::wstring::npos
                && std::none_of(shelf->items.begin(), shelf->items.end(), [&](const BookshelfItem& i) { return same(i.path, e.path); }))
                shelf->items.push_back({ e.name, e.path });
    }
    for (const auto& s : shelves)
        if (const int rating = RatingOfShelfId(s.id))
            for (const auto& item : s.items)
            {
                auto it = std::find_if(stars.items.begin(), stars.items.end(), [&](const StarEntry& e) { return same(e.path, item.path); });
                if (it != stars.items.end()) it->rating = rating;
                else stars.items.insert(stars.items.begin(), makeEntry(item.path, rating));
            }
    shelves.erase(std::remove_if(shelves.begin(), shelves.end(),
        [](const BookshelfCategory& s) { return RatingOfShelfId(s.id) > 0; }), shelves.end());
}
