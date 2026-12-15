#include <gtest/gtest.h>
#include "../src/lzh_names.h"
#include <cstring>

namespace {
using Bytes = std::vector<uint8_t>;

void Put16(Bytes& b, uint32_t v) { b.push_back(v & 0xFF); b.push_back((v >> 8) & 0xFF); }
void Put32(Bytes& b, uint32_t v) { for (int i = 0; i < 4; i++) b.push_back((v >> (8 * i)) & 0xFF); }

// 基本の部分（方式〜レベル）。packed は圧縮後の大きさ
void PutCommon(Bytes& b, uint32_t packed, uint8_t level)
{
    for (char c : std::string("-lh0-")) b.push_back((uint8_t)c);
    Put32(b, packed); Put32(b, packed); Put32(b, 0); b.push_back(0x20); b.push_back(level);
}

Bytes Level0(const std::string& name, const std::string& data)
{
    Bytes body;
    PutCommon(body, (uint32_t)data.size(), 0);
    body.push_back((uint8_t)name.size());
    body.insert(body.end(), name.begin(), name.end());
    Put16(body, 0); // CRC（読まない）
    Bytes b = { (uint8_t)body.size(), 0 }; // 大きさは先頭2バイト（大きさ・チェックサム）を除いた分
    b.insert(b.end(), body.begin(), body.end());
    b.insert(b.end(), data.begin(), data.end());
    return b;
}

Bytes Ext(uint8_t type, const std::string& s, uint32_t nextSize)
{
    Bytes e = { type };
    e.insert(e.end(), s.begin(), s.end());
    Put16(e, nextSize);
    return e;
}

// level 2: ファイル名とディレクトリ名を拡張ヘッダーで持つ
Bytes Level2(const std::string& dir, const std::string& name, const std::string& data)
{
    Bytes e1 = Ext(0x01, name, dir.empty() ? 0 : (uint32_t)(dir.size() + 3));
    Bytes e2 = dir.empty() ? Bytes() : Ext(0x02, dir, 0);
    Bytes b;
    const uint32_t total = 26 + (uint32_t)(e1.size() + e2.size());
    Put16(b, total);
    PutCommon(b, (uint32_t)data.size(), 2);
    Put16(b, 0);       // CRC
    b.push_back('M');  // OS
    Put16(b, (uint32_t)e1.size());
    b.insert(b.end(), e1.begin(), e1.end());
    b.insert(b.end(), e2.begin(), e2.end());
    b.insert(b.end(), data.begin(), data.end());
    return b;
}

// level 1: 基本のヘッダーに名前、拡張ヘッダーにディレクトリ名。圧縮後の大きさは拡張ヘッダーを含む
Bytes Level1(const std::string& dir, const std::string& name, const std::string& data)
{
    Bytes e = dir.empty() ? Bytes() : Ext(0x02, dir, 0);
    Bytes body;
    PutCommon(body, (uint32_t)(data.size() + e.size()), 1);
    body.push_back((uint8_t)name.size());
    body.insert(body.end(), name.begin(), name.end());
    Put16(body, 0);       // CRC
    body.push_back('M');  // OS
    Put16(body, (uint32_t)e.size());
    Bytes b = { (uint8_t)body.size(), 0 };
    b.insert(b.end(), body.begin(), body.end());
    b.insert(b.end(), e.begin(), e.end());
    b.insert(b.end(), data.begin(), data.end());
    return b;
}

bool Read(const Bytes& all, std::vector<std::string>& names)
{
    return ReadLzhNames([&](uint64_t pos, void* buf, size_t size) -> size_t {
        if (pos >= all.size()) return 0;
        const size_t n = std::min(size, (size_t)(all.size() - pos));
        memcpy(buf, all.data() + pos, n);
        return n;
    }, names);
}

Bytes Join(std::initializer_list<Bytes> parts)
{
    Bytes all;
    for (auto& p : parts) all.insert(all.end(), p.begin(), p.end());
    all.push_back(0); // 終わり
    return all;
}

const std::string kSjis = "\x95\x5C\x8E\x86.png"; // 「表紙.png」（2バイト目に 0x5C）
}

TEST(LzhNames, Level0InOrder)
{
    std::vector<std::string> names;
    ASSERT_TRUE(Read(Join({ Level0("01.png", "aaa"), Level0(kSjis, "bb"), Level0("03.png", "") }), names));
    ASSERT_EQ(names.size(), 3u);
    EXPECT_EQ(names[0], "01.png");
    EXPECT_EQ(names[1], kSjis); // 0x5C で区切らず、そのまま返す
    EXPECT_EQ(names[2], "03.png");
}

TEST(LzhNames, Level2WithDirectory)
{
    std::vector<std::string> names;
    ASSERT_TRUE(Read(Join({ Level2("", "a.png", "x"), Level2("sub\xFF" "deep\xFF", kSjis, "yy") }), names));
    ASSERT_EQ(names.size(), 2u);
    EXPECT_EQ(names[0], "a.png");
    EXPECT_EQ(names[1], "sub\\deep\\" + kSjis);
}

TEST(LzhNames, Level1WithDirectory)
{
    std::vector<std::string> names;
    ASSERT_TRUE(Read(Join({ Level1("dir", "b.png", "zz"), Level1("", "c.png", "") }), names));
    ASSERT_EQ(names.size(), 2u);
    EXPECT_EQ(names[0], "dir\\b.png");
    EXPECT_EQ(names[1], "c.png");
}

TEST(LzhNames, MixedLevelsAndNoEndMark)
{
    Bytes all = Join({ Level0("1.png", "a"), Level2("", "2.png", "b"), Level1("", "3.png", "c") });
    all.pop_back(); // 終わりの 0 が無くても、ファイルの終わりで止まる
    std::vector<std::string> names;
    ASSERT_TRUE(Read(all, names));
    ASSERT_EQ(names.size(), 3u);
    EXPECT_EQ(names[2], "3.png");
}

TEST(LzhNames, BrokenOrUnknownHeader)
{
    std::vector<std::string> names;
    Bytes broken = Level0("01.png", "aaa");
    broken.resize(10); // ヘッダーの途中で切れている
    EXPECT_FALSE(Read(broken, names));

    Bytes level3 = Level0("01.png", "aaa");
    level3[2 + 18] = 3; // レベル 3 は読まない
    EXPECT_FALSE(Read(level3, names));

    Bytes notLzh = { 'P', 'K', 3, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    EXPECT_FALSE(Read(notLzh, names));
}
