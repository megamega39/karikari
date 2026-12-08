#pragma once
// グリッド表示のサムネイルを覚えておく置き場（使った順。合計の大きさが上限を超えたら、一番長く使っていない物から捨てる）
#include <cstddef>
#include <functional>
#include <list>
#include <string>
#include <unordered_map>
#include <utility>

template <typename Value>
class LruByteCache
{
public:
    LruByteCache(size_t budgetBytes, std::function<void(Value&)> release)
        : m_budget(budgetBytes), m_release(std::move(release)) {}
    ~LruByteCache() { Clear(); }
    LruByteCache(const LruByteCache&) = delete;
    LruByteCache& operator=(const LruByteCache&) = delete;

    // 見つかれば「今使った」にして返す。無ければ nullptr
    const Value* Get(const std::wstring& key)
    {
        auto it = m_index.find(key);
        if (it == m_index.end()) return nullptr;
        m_order.splice(m_order.begin(), m_order, it->second);
        return &it->second->value;
    }

    // 入れる（同じ鍵があれば置き換える）。上限を超えたら古い物から捨てる。入れた物自体は捨てない
    void Put(const std::wstring& key, Value value, size_t bytes)
    {
        if (auto it = m_index.find(key); it != m_index.end()) Erase(it->second);
        m_order.push_front({ key, std::move(value), bytes });
        m_index[key] = m_order.begin();
        m_bytes += bytes;
        while (m_bytes > m_budget && m_order.size() > 1) Erase(std::prev(m_order.end()));
    }

    void Clear()
    {
        for (auto& e : m_order) if (m_release) m_release(e.value);
        m_order.clear();
        m_index.clear();
        m_bytes = 0;
    }

    size_t Count() const { return m_order.size(); }
    size_t Bytes() const { return m_bytes; }

private:
    struct Entry { std::wstring key; Value value; size_t bytes; };
    using Iter = typename std::list<Entry>::iterator;

    void Erase(Iter it)
    {
        if (m_release) m_release(it->value);
        m_bytes -= it->bytes;
        m_index.erase(it->key);
        m_order.erase(it);
    }

    size_t m_budget;
    std::function<void(Value&)> m_release;
    std::list<Entry> m_order; // 先頭が一番新しい
    std::unordered_map<std::wstring, Iter> m_index;
    size_t m_bytes = 0;
};

// サムネイルの鍵。中身（大きさ・更新日時）・サムネイルの大きさ・地の色が変われば別の鍵になる
inline std::wstring ThumbCacheKey(const std::wstring& path, unsigned long long size,
                                  unsigned long long lastWrite, int thumbSize, unsigned long bk)
{
    std::wstring key;
    key.reserve(path.size() + 64);
    for (wchar_t c : path) key += (c >= L'A' && c <= L'Z') ? (wchar_t)(c - L'A' + L'a') : c;
    key += L'|' + std::to_wstring(size) + L'|' + std::to_wstring(lastWrite)
         + L'|' + std::to_wstring(thumbSize) + L'|' + std::to_wstring(bk);
    return key;
}
