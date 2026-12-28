#pragma once
// 5 段階の星。星の付いた物は、本棚の「★★★★★」〜「★」の棚に入っている物、という形で覚える（別のファイルは作らない）
#include "bookshelf.h"
#include "natural_sort.h"
#include <algorithm>

constexpr int kMaxRating = 5;

inline std::wstring RatingShelfId(int rating) { return L"rating-" + std::to_wstring(rating); }

// 星の棚なら 1〜5、ふつうの棚なら 0
inline int RatingOfShelfId(const std::wstring& id)
{
    for (int r = 1; r <= kMaxRating; r++)
        if (id == RatingShelfId(r)) return r;
    return 0;
}

inline std::wstring RatingText(int rating) { return std::wstring((size_t)std::clamp(rating, 0, kMaxRating), L'★'); }

// 棚の並び: 星の棚が先（向きによらず ★5 から）、その後にふつうの棚を名前順
inline bool ShelfCategoryLess(const BookshelfCategory& a, const BookshelfCategory& b, bool desc)
{
    const int ra = RatingOfShelfId(a.id), rb = RatingOfShelfId(b.id);
    if (ra != rb) return ra > rb;
    const int cmp = NaturalPathCompare(a.name, b.name);
    return desc ? cmp > 0 : cmp < 0;
}

// 星を付け直す（0 = 外す）。入る星の棚はいつも1つだけ。棚が無ければ 5 つとも作る
inline void ApplyRating(std::vector<BookshelfCategory>& cats, const BookshelfItem& item, int rating)
{
    auto same = [&](const BookshelfItem& i) { return _wcsicmp(i.path.c_str(), item.path.c_str()) == 0; };
    for (auto& c : cats)
    {
        const int r = RatingOfShelfId(c.id);
        if (r > 0 && r != rating) c.items.erase(std::remove_if(c.items.begin(), c.items.end(), same), c.items.end());
    }
    if (rating < 1 || rating > kMaxRating) return;
    for (int r = kMaxRating; r >= 1; r--)
        if (std::none_of(cats.begin(), cats.end(), [&](const BookshelfCategory& c) { return c.id == RatingShelfId(r); }))
            cats.push_back({ RatingShelfId(r), RatingText(r), {}, L"" });
    for (auto& c : cats)
        if (c.id == RatingShelfId(rating) && std::none_of(c.items.begin(), c.items.end(), same)) c.items.push_back(item);
}

// 横に並んだ 5 つの星の、x の所の星（1〜5）。はみ出した所は端の星
inline int StarAt(int x, int left, int starW)
{
    return starW <= 0 ? 1 : std::clamp(x < left ? 1 : (x - left) / starW + 1, 1, kMaxRating);
}
