#pragma once
// LZH 書庫の各項目の名前を、ヘッダーから生のバイト列のまま読む。Windows に頼らない。
// 7z.dll は LZH の名前を「Windows の既定の文字コード」で読むが、karikari は UTF-8 で動くので
// Shift_JIS の名前が化ける（文字に直す前に 0x5C で区切ってしまう所もある）。名前だけはこちらで読む
#include <cstdint>
#include <string>
#include <vector>

// read(位置, 置き場所, 大きさ) → 読めたバイト数
// names: 書庫の中の順（7z.dll の項目の番号と同じ順）。区切りは '\\'（ディレクトリ名と 0xFF）。
// 読めないヘッダー（level 3・壊れている）があれば false
template <class ReadAt>
inline bool ReadLzhNames(ReadAt readAt, std::vector<std::string>& names)
{
    names.clear();
    auto le16 = [](const uint8_t* p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8); };
    auto le32 = [](const uint8_t* p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); };
    auto toSep = [](std::string s) { for (char& c : s) if ((uint8_t)c == 0xFF) c = '\\'; return s; };

    // 拡張ヘッダー（[種類][中身][次の大きさ 2]）をたどり、ファイル名・ディレクトリ名を拾う
    auto readExt = [&](uint64_t pos, uint32_t size, std::string& name, std::string& dir) -> bool {
        for (int guard = 0; size != 0; guard++)
        {
            if (size < 3 || guard > 1000) return false;
            std::vector<uint8_t> e(size);
            if (readAt(pos, e.data(), size) != size) return false;
            if (e[0] == 0x01) name.assign((const char*)&e[1], size - 3);
            else if (e[0] == 0x02) dir.assign((const char*)&e[1], size - 3);
            pos += size;
            size = le16(&e[size - 2]);
        }
        return true;
    };

    uint64_t pos = 0;
    for (int guard = 0; guard < 1000000; guard++)
    {
        uint8_t h[26] = {};
        const size_t got = readAt(pos, h, sizeof(h));
        if (got == 0 || h[0] == 0) return true; // 終わり
        if (got < 22 || h[2] != '-' || h[6] != '-') return false;
        const int level = h[20];
        const uint32_t packed = le32(&h[7]);
        std::string name, dir;
        uint64_t next = 0;
        if (level == 0 || level == 1)
        {
            const uint32_t hsize = h[0]; // 先頭の2バイトを除いた大きさ
            std::vector<uint8_t> b(hsize + 2);
            if (readAt(pos, b.data(), b.size()) != b.size()) return false;
            const uint32_t nameLen = b[21];
            if (22 + nameLen > b.size()) return false;
            name.assign((const char*)&b[22], nameLen);
            if (level == 1)
            {
                // 基本のヘッダーの最後の2バイトが、最初の拡張ヘッダーの大きさ。圧縮後の大きさは拡張ヘッダーを含む
                if (b.size() < 22 + nameLen + 2 + 1 + 2) return false;
                if (!readExt(pos + b.size(), le16(&b[b.size() - 2]), name, dir)) return false;
            }
            next = pos + b.size() + packed;
        }
        else if (level == 2)
        {
            const uint32_t total = le16(&h[0]);
            if (total < 26 || got < 26) return false;
            if (!readExt(pos + 26, le16(&h[24]), name, dir)) return false;
            next = pos + total + packed;
        }
        else return false;

        std::string full = toSep(dir);
        if (!full.empty() && full.back() != '\\') full += '\\';
        full += toSep(name);
        names.push_back(full);
        pos = next;
    }
    return false;
}
