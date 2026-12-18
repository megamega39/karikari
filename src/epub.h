#pragma once
// EPUB（中身は ZIP）のページの順番を、中の XML から読む。書庫や COM に頼らない文字列の処理だけ。
// 画像の EPUB（漫画など）を本として開くためなので、spine の各項目から「そのページの画像」を1枚ずつ取り出す
#include <windows.h>
#include <string>
#include <vector>
#include <map>
#include <cctype>

namespace epub_detail {

inline std::string Lower(std::string s)
{
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

// 名前の「接頭辞:」を外す（opf:item → item、xlink:href → href）
inline std::string LocalName(const std::string& s)
{
    const size_t pos = s.find(':');
    return pos == std::string::npos ? s : s.substr(pos + 1);
}

// &amp; などの文字参照を戻す（パスに出てくる物だけで足りる）
inline std::string Unescape(const std::string& s)
{
    std::string out;
    for (size_t i = 0; i < s.size(); i++)
    {
        if (s[i] == '&')
        {
            const size_t end = s.find(';', i);
            if (end != std::string::npos && end - i <= 8)
            {
                const std::string ent = s.substr(i + 1, end - i - 1);
                if (ent == "amp") { out += '&'; i = end; continue; }
                if (ent == "lt") { out += '<'; i = end; continue; }
                if (ent == "gt") { out += '>'; i = end; continue; }
                if (ent == "quot") { out += '"'; i = end; continue; }
                if (ent == "apos") { out += '\''; i = end; continue; }
            }
        }
        out += s[i];
    }
    return out;
}

struct Tag {
    std::string name;                         // 小文字・接頭辞なし
    std::map<std::string, std::string> attrs; // 名前は小文字・接頭辞なし
};

// 開きタグ（と空タグ）を順に f(tag) に渡す。f が false を返したらやめる。コメント・<? ?>・<! > は飛ばす
template <class F>
inline void ForEachTag(const std::string& xml, F f)
{
    size_t i = 0;
    while ((i = xml.find('<', i)) != std::string::npos)
    {
        if (xml.compare(i, 4, "<!--") == 0) { const size_t e = xml.find("-->", i + 4); if (e == std::string::npos) return; i = e + 3; continue; }
        if (xml.compare(i, 9, "<![CDATA[") == 0) { const size_t e = xml.find("]]>", i + 9); if (e == std::string::npos) return; i = e + 3; continue; }
        if (i + 1 < xml.size() && (xml[i + 1] == '?' || xml[i + 1] == '!' || xml[i + 1] == '/'))
        {
            const size_t e = xml.find('>', i + 1);
            if (e == std::string::npos) return;
            i = e + 1;
            continue;
        }
        size_t p = i + 1;
        const size_t nameStart = p;
        while (p < xml.size() && !std::isspace((unsigned char)xml[p]) && xml[p] != '>' && xml[p] != '/') p++;
        Tag tag;
        tag.name = Lower(LocalName(xml.substr(nameStart, p - nameStart)));
        // 属性
        for (;;)
        {
            while (p < xml.size() && std::isspace((unsigned char)xml[p])) p++;
            if (p >= xml.size()) return;
            if (xml[p] == '>' || xml[p] == '/') break;
            const size_t keyStart = p;
            while (p < xml.size() && xml[p] != '=' && xml[p] != '>' && !std::isspace((unsigned char)xml[p])) p++;
            std::string key = Lower(LocalName(xml.substr(keyStart, p - keyStart)));
            while (p < xml.size() && std::isspace((unsigned char)xml[p])) p++;
            if (p < xml.size() && xml[p] == '=')
            {
                p++;
                while (p < xml.size() && std::isspace((unsigned char)xml[p])) p++;
                if (p >= xml.size()) return;
                std::string value;
                if (xml[p] == '"' || xml[p] == '\'')
                {
                    const char q = xml[p];
                    const size_t e = xml.find(q, p + 1);
                    if (e == std::string::npos) return;
                    value = xml.substr(p + 1, e - p - 1);
                    p = e + 1;
                }
                else
                {
                    const size_t vs = p;
                    while (p < xml.size() && !std::isspace((unsigned char)xml[p]) && xml[p] != '>') p++;
                    value = xml.substr(vs, p - vs);
                }
                if (!tag.attrs.count(key)) tag.attrs[key] = Unescape(value);
            }
            else if (key.empty()) p++; // 進まない文字があっても止まらない
        }
        const size_t e = xml.find('>', p);
        if (e == std::string::npos) return;
        i = e + 1;
        if (!f(tag)) return;
    }
}

inline std::wstring Utf8ToWide(const std::string& s)
{
    if (s.empty()) return L"";
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    if (n <= 0) return L"";
    std::wstring w((size_t)n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}

inline int HexValue(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

} // namespace epub_detail

// href を、それが書かれていたファイル baseFile（書庫の中のパス）から解いた書庫の中のパスにする（区切りは /）。
// # や ? の後ろは捨て、%xx を戻す。書庫の外へ出る（.. が多すぎる）・外の URL なら空
inline std::wstring EpubResolve(const std::wstring& baseFile, const std::string& href)
{
    using namespace epub_detail;
    std::string h = href.substr(0, href.find_first_of("#?"));
    if (h.empty() || h.find("://") != std::string::npos || Lower(h).rfind("data:", 0) == 0) return L"";
    std::string decoded;
    for (size_t i = 0; i < h.size(); i++)
    {
        if (h[i] == '%' && i + 2 < h.size() && HexValue(h[i + 1]) >= 0 && HexValue(h[i + 2]) >= 0)
        {
            decoded += (char)(HexValue(h[i + 1]) * 16 + HexValue(h[i + 2]));
            i += 2;
        }
        else decoded += h[i];
    }
    std::wstring rel = Utf8ToWide(decoded);
    for (auto& c : rel) if (c == L'\\') c = L'/';
    std::wstring base = baseFile;
    for (auto& c : base) if (c == L'\\') c = L'/';
    std::wstring joined;
    if (!rel.empty() && rel[0] == L'/') joined = rel.substr(1);
    else
    {
        const size_t slash = base.rfind(L'/');
        joined = (slash == std::wstring::npos ? L"" : base.substr(0, slash + 1)) + rel;
    }
    std::vector<std::wstring> parts;
    size_t start = 0;
    while (start <= joined.size())
    {
        size_t end = joined.find(L'/', start);
        if (end == std::wstring::npos) end = joined.size();
        const std::wstring part = joined.substr(start, end - start);
        if (part == L"..")
        {
            if (parts.empty()) return L"";
            parts.pop_back();
        }
        else if (!part.empty() && part != L".") parts.push_back(part);
        start = end + 1;
    }
    std::wstring out;
    for (size_t i = 0; i < parts.size(); i++) out += (i ? L"/" : L"") + parts[i];
    return out;
}

// META-INF/container.xml から OPF のパス（最初の rootfile の full-path。書庫の一番上から）
inline std::wstring EpubRootfilePath(const std::string& containerXml)
{
    std::wstring out;
    epub_detail::ForEachTag(containerXml, [&](const epub_detail::Tag& t) {
        if (t.name != "rootfile") return true;
        auto it = t.attrs.find("full-path");
        if (it == t.attrs.end() || it->second.empty()) return true;
        out = EpubResolve(L"", it->second);
        return false;
    });
    return out;
}

struct EpubSpineItem {
    std::wstring path; // 書庫の中のパス（区切りは /）
    bool image;        // そのまま画像（でなければ XHTML などの文書）
};

// OPF の spine の順に、項目のパスと画像かどうか。opfPath は OPF 自身の書庫の中のパス（href はそこから解く）
inline std::vector<EpubSpineItem> EpubSpineItems(const std::string& opfXml, const std::wstring& opfPath)
{
    using namespace epub_detail;
    std::map<std::string, std::pair<std::string, std::string>> manifest; // id → (href, media-type)
    std::vector<std::string> spine;
    ForEachTag(opfXml, [&](const Tag& t) {
        if (t.name == "item")
        {
            auto id = t.attrs.find("id"), href = t.attrs.find("href");
            if (id != t.attrs.end() && href != t.attrs.end())
            {
                auto mt = t.attrs.find("media-type");
                manifest[id->second] = { href->second, mt == t.attrs.end() ? "" : Lower(mt->second) };
            }
        }
        else if (t.name == "itemref")
        {
            auto idref = t.attrs.find("idref");
            if (idref != t.attrs.end()) spine.push_back(idref->second);
        }
        return true;
    });
    std::vector<EpubSpineItem> out;
    for (auto& id : spine)
    {
        auto it = manifest.find(id);
        if (it == manifest.end()) continue;
        const std::wstring path = EpubResolve(opfPath, it->second.first);
        if (path.empty()) continue;
        const std::string& mt = it->second.second;
        // SVG は karikari では描けないので、中の <image> を探す文書として扱う
        const bool image = mt.rfind("image/", 0) == 0 && mt.find("svg") == std::string::npos;
        out.push_back({ path, image });
    }
    return out;
}

// XHTML（か SVG）の中の最初の画像（<img src> か <image href / xlink:href>）を、xhtmlPath から解いたパス。無ければ空
inline std::wstring EpubFirstImage(const std::string& xhtml, const std::wstring& xhtmlPath)
{
    std::wstring out;
    epub_detail::ForEachTag(xhtml, [&](const epub_detail::Tag& t) {
        const char* key = t.name == "img" ? "src" : t.name == "image" ? "href" : nullptr;
        if (!key) return true;
        auto it = t.attrs.find(key);
        if (it == t.attrs.end() || it->second.empty()) return true;
        out = EpubResolve(xhtmlPath, it->second);
        return out.empty(); // 解けなかったら次を探す
    });
    return out;
}
