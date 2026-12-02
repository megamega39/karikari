#pragma once
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <list>
#include <string>
#include <unordered_map>
#include <vector>

// 先読みの範囲を、残したい順に並べる（番号の列）。先頭が表示中。
// 進行方向の3枚 → 戻る方向の2枚 → 進行方向の残り → 戻る方向の残り
inline std::vector<int> PrefetchOrder(int current, int direction, int total, int fwd, int rev)
{
    std::vector<int> order;
    const int dir = direction < 0 ? -1 : 1;
    auto add = [&](int offset) {
        const int i = current + offset * dir;
        if (i >= 0 && i < total) order.push_back(i);
    };
    if (current < 0 || current >= total) return order;
    add(0);
    for (int i = 1; i <= std::min(fwd, 3); i++) add(i);
    for (int i = 1; i <= std::min(rev, 2); i++) add(-i);
    for (int i = 4; i <= fwd; i++) add(i);
    for (int i = 3; i <= rev; i++) add(-i);
    return order;
}

// 順位のついたキャッシュ。順位は先読みの範囲（SetWindow）で決まり、範囲の外は「なし」。
// 入りきらない時は、順位のないもの（古い順）→ 順位の低いもの の順に追い出す
template <class T>
class RankedCache
{
    struct Entry { std::wstring key; T value; size_t bytes; };
    using List = std::list<Entry>;
    List lru_; // 先頭が最近使ったもの
    std::unordered_map<std::wstring, typename List::iterator> map_;
    std::unordered_map<std::wstring, int> rank_;
    int must_ = 0; // この順位までは、上限を超えても入れる
    size_t total_ = 0, max_ = 0;

    static constexpr int kNone = 0x7FFFFFFF;

    int Rank(const std::wstring& key) const
    {
        auto it = rank_.find(key);
        return it == rank_.end() ? kNone : it->second;
    }
    void Erase(typename List::iterator it)
    {
        total_ -= it->bytes;
        map_.erase(it->key);
        lru_.erase(it);
    }
    // need を足しても収まるまで追い出す。順位が above より低いものだけが対象
    void EvictFor(size_t need, int above)
    {
        while (!lru_.empty() && total_ + need > max_)
        {
            auto victim = lru_.end();
            int worst = above;
            for (auto it = lru_.end(); it != lru_.begin();)
            {
                --it; // 古い順。同じ順位なら古いほうを選ぶ
                const int r = Rank(it->key);
                if (r > worst) { worst = r; victim = it; if (r == kNone) break; }
            }
            if (victim == lru_.end()) return;
            Erase(victim);
        }
    }

public:
    void SetMax(size_t bytes) { max_ = bytes; EvictFor(0, must_); }
    size_t Max() const { return max_; }
    size_t Total() const { return total_; }
    size_t Count() const { return lru_.size(); }

    void SetWindow(const std::vector<std::wstring>& keys, int must)
    {
        rank_.clear();
        for (size_t i = 0; i < keys.size(); i++) rank_.emplace(keys[i], (int)i);
        must_ = must;
    }
    bool InWindow(const std::wstring& key) const { return rank_.count(key) != 0; }
    bool Contains(const std::wstring& key) const { return map_.count(key) != 0; }

    T Get(const std::wstring& key)
    {
        auto it = map_.find(key);
        if (it == map_.end()) return T();
        lru_.splice(lru_.begin(), lru_, it->second);
        return it->second->value;
    }

    // 表示するもの。必ず入れる
    void Put(const std::wstring& key, T value, size_t bytes)
    {
        if (auto it = map_.find(key); it != map_.end()) Erase(it->second);
        EvictFor(bytes, -1);
        lru_.push_front({ key, std::move(value), bytes });
        map_[key] = lru_.begin();
        total_ += bytes;
    }

    // 先読みしたものが入るか（自分より順位の低いものは追い出せる）
    bool Accepts(const std::wstring& key, size_t bytes) const
    {
        const int r = Rank(key);
        if (Contains(key)) return false;
        if (r <= must_) return true;
        size_t keep = 0;
        for (auto& e : lru_) if (Rank(e.key) <= r) keep += e.bytes;
        return keep + bytes <= max_;
    }

    bool PutPrefetched(const std::wstring& key, T value, size_t bytes)
    {
        if (!Accepts(key, bytes)) return false;
        EvictFor(bytes, Rank(key));
        lru_.push_front({ key, std::move(value), bytes });
        map_[key] = lru_.begin();
        total_ += bytes;
        return true;
    }

    void Clear() { lru_.clear(); map_.clear(); total_ = 0; }

    // 値が一致する項目の鍵（なければ空）
    template <class Match>
    std::wstring FindKeyIf(Match match) const
    {
        for (auto& e : lru_)
            if (match(e.value)) return e.key;
        return {};
    }

    template <class Match>
    void EraseIf(Match match)
    {
        for (auto it = lru_.begin(); it != lru_.end();)
        {
            auto next = std::next(it);
            if (match(it->key)) Erase(it);
            it = next;
        }
    }
};
