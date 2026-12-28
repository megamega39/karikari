#pragma once
// 画像の補正の値と計算（変換表・自動補正・保存の形）。Windows に頼らない
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <string>
#include <vector>

struct CurvePoint {
    int x = 0, y = 0; // 0〜255
    bool operator==(const CurvePoint& o) const { return x == o.x && y == o.y; }
};
using ToneCurve = std::vector<CurvePoint>; // x の小さい順。空 = まっすぐ（何もしない）
constexpr int kMaxCurvePoints = 16;

enum CorrectionTone { ToneColor = 0, ToneGray = 1, ToneSepia = 2 };

struct CorrectionParams {
    int autoLevel = 0;      // 自動補正の強さ（0〜100）
    int brightness = 0;     // -100〜100
    int contrast = 0;       // -100〜100
    int sharpen = 0;        // 0〜300（%）
    int sharpRadius = 10;   // 0.1 画素単位（5〜50）
    int sharpThreshold = 3; // これより小さい明るさの差は強調しない（0〜50）
    int blur = 0;           // ぼかしの半径。0.1 画素単位（0〜50）
    int paper = 0;          // 黄ばみ取りの強さ（0〜100）
    int temperature = 0;    // -100（青い）〜100（赤い）
    int saturation = 0;     // -100〜100
    int tone = ToneColor;
    int invert = 0;
    int gamma = 100;        // 0.01 単位（20〜500）。大きいと明るい
    int inBlack = 0, inWhite = 255, outBlack = 0, outWhite = 255;
    ToneCurve curve[4];     // 全体・赤・緑・青
};

struct CorrectionField { const wchar_t* name; int CorrectionParams::* member; int lo, hi; };
inline const CorrectionField kCorrectionFields[] = {
    { L"auto", &CorrectionParams::autoLevel, 0, 100 },
    { L"brightness", &CorrectionParams::brightness, -100, 100 },
    { L"contrast", &CorrectionParams::contrast, -100, 100 },
    { L"sharpen", &CorrectionParams::sharpen, 0, 300 },
    { L"radius", &CorrectionParams::sharpRadius, 5, 50 },
    { L"threshold", &CorrectionParams::sharpThreshold, 0, 50 },
    { L"blur", &CorrectionParams::blur, 0, 50 },
    { L"paper", &CorrectionParams::paper, 0, 100 },
    { L"temperature", &CorrectionParams::temperature, -100, 100 },
    { L"saturation", &CorrectionParams::saturation, -100, 100 },
    { L"tone", &CorrectionParams::tone, 0, 2 },
    { L"invert", &CorrectionParams::invert, 0, 1 },
    { L"gamma", &CorrectionParams::gamma, 20, 500 },
    { L"inblack", &CorrectionParams::inBlack, 0, 254 },
    { L"inwhite", &CorrectionParams::inWhite, 1, 255 },
    { L"outblack", &CorrectionParams::outBlack, 0, 255 },
    { L"outwhite", &CorrectionParams::outWhite, 0, 255 },
};
inline const wchar_t* const kCurveNames[4] = { L"curve", L"curver", L"curveg", L"curveb" };

inline bool operator==(const CorrectionParams& a, const CorrectionParams& b)
{
    for (const auto& f : kCorrectionFields) if (a.*f.member != b.*f.member) return false;
    for (int i = 0; i < 4; i++) if (a.curve[i] != b.curve[i]) return false;
    return true;
}
inline bool operator!=(const CorrectionParams& a, const CorrectionParams& b) { return !(a == b); }

// 絵が変わらない設定か（シャープを使わない時の半径・しきい値の違いは見ない）
inline bool IsNeutralCorrection(CorrectionParams p)
{
    if (!p.sharpen) { p.sharpRadius = CorrectionParams().sharpRadius; p.sharpThreshold = CorrectionParams().sharpThreshold; }
    return p == CorrectionParams();
}

// === トーンカーブ ===

// x の順に並べ、同じ x は後の物を残し、範囲と数に収める。両端の点が無ければ足す。まっすぐなら空にする
inline ToneCurve NormalizeCurve(ToneCurve c)
{
    for (auto& p : c) { p.x = std::clamp(p.x, 0, 255); p.y = std::clamp(p.y, 0, 255); }
    std::stable_sort(c.begin(), c.end(), [](const CurvePoint& a, const CurvePoint& b) { return a.x < b.x; });
    ToneCurve out;
    for (const auto& p : c)
    {
        if (!out.empty() && out.back().x == p.x) out.back() = p;
        else out.push_back(p);
    }
    if (out.empty()) return out;
    if (out.front().x != 0) out.insert(out.begin(), { 0, 0 });
    if (out.back().x != 255) out.push_back({ 255, 255 });
    while ((int)out.size() > kMaxCurvePoints) out.erase(out.end() - 2);
    if (std::all_of(out.begin(), out.end(), [](const CurvePoint& p) { return p.x == p.y; })) out.clear();
    return out;
}

// 点を通るなめらかな線（行き過ぎない 3 次補間）。x・戻り値は 0〜1
class CurveEval
{
public:
    explicit CurveEval(const ToneCurve& c) : c_(c), m_(c.size())
    {
        const size_t n = c.size();
        if (n < 2) return;
        std::vector<double> d(n - 1);
        for (size_t i = 0; i + 1 < n; i++) d[i] = double(c[i + 1].y - c[i].y) / std::max(1, c[i + 1].x - c[i].x);
        m_[0] = d[0];
        m_[n - 1] = d[n - 2];
        for (size_t i = 1; i + 1 < n; i++) m_[i] = d[i - 1] * d[i] <= 0 ? 0 : (d[i - 1] + d[i]) / 2;
        for (size_t i = 0; i + 1 < n; i++)
        {
            if (d[i] == 0) { m_[i] = m_[i + 1] = 0; continue; }
            const double a = m_[i] / d[i], b = m_[i + 1] / d[i], s = a * a + b * b;
            if (s > 9) { const double t = 3 / std::sqrt(s); m_[i] = t * a * d[i]; m_[i + 1] = t * b * d[i]; }
        }
    }
    double operator()(double v) const
    {
        if (c_.size() < 2) return v;
        const double x = std::clamp(v, 0.0, 1.0) * 255;
        size_t i = 0;
        while (i + 2 < c_.size() && x > c_[i + 1].x) i++;
        const double h = std::max(1, c_[i + 1].x - c_[i].x), t = (x - c_[i].x) / h;
        const double t2 = t * t, t3 = t2 * t;
        const double y = (2 * t3 - 3 * t2 + 1) * c_[i].y + (t3 - 2 * t2 + t) * h * m_[i]
                       + (-2 * t3 + 3 * t2) * c_[i + 1].y + (t3 - t2) * h * m_[i + 1];
        return std::clamp(y / 255, 0.0, 1.0);
    }
private:
    ToneCurve c_;
    std::vector<double> m_;
};

// === ページを調べる（自動補正・黄ばみ取り・分布のグラフ） ===

struct PageStats {
    bool valid = false;
    float black = 0, white = 1;      // 線の黒・紙の白とみなす明るさ
    bool hasPaper = false;
    float paper[3] = { 1, 1, 1 };    // 紙の色（赤・緑・青）
    float histogram[256] = {};       // 明るさの分布（足して 1）
};

inline double LumaOf(double r, double g, double b) { return 0.299 * r + 0.587 * g + 0.114 * b; }

// bgra: 1 画素 4 バイト（青・緑・赤・不透明度）
inline PageStats AnalyzePage(const unsigned char* bgra, int w, int h, int stride)
{
    PageStats s;
    if (!bgra || w <= 0 || h <= 0) return s;
    std::vector<double> count(256), sum[3];
    for (auto& v : sum) v.resize(256);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
        {
            const unsigned char* p = bgra + (size_t)y * stride + (size_t)x * 4;
            const int l = std::min(255, (int)(LumaOf(p[2], p[1], p[0]) + 0.5));
            count[l]++;
            for (int c = 0; c < 3; c++) sum[c][l] += p[2 - c];
        }
    const double total = (double)w * h;
    for (int i = 0; i < 256; i++) s.histogram[i] = (float)(count[i] / total);

    auto percentile = [&](double q) {
        double acc = 0;
        for (int i = 0; i < 256; i++) { acc += count[i] / total; if (acc >= q) return i; }
        return 255;
    };
    // 紙: 明るい側で、いちばん固まっている所
    constexpr int kSpread = 12;
    int mode = 0;
    double best = 0;
    for (int m = 100; m < 256; m++)
    {
        double mass = 0;
        for (int i = m - 4; i <= std::min(255, m + 4); i++) mass += count[i];
        if (mass > best * 1.0001) { best = mass; mode = m; }
    }
    double mass = 0, rgb[3] = {};
    for (int i = std::max(0, mode - kSpread); i <= std::min(255, mode + kSpread); i++)
    {
        mass += count[i];
        for (int c = 0; c < 3; c++) rgb[c] += sum[c][i];
    }
    const bool paper = mass / total >= 0.2;
    if (paper)
    {
        for (int c = 0; c < 3; c++) s.paper[c] = (float)(rgb[c] / mass / 255);
        const float hi = std::max({ s.paper[0], s.paper[1], s.paper[2] }), lo = std::min({ s.paper[0], s.paper[1], s.paper[2] });
        s.hasPaper = hi - lo <= 0.4f && lo > 0.1f; // 色が濃すぎる物は紙ではなく絵（空など）
    }
    // 紙のむらも白くなるよう、紙の明るさより少し下を白とする
    const int white = s.hasPaper ? mode - 6 : percentile(0.995);
    s.black = std::min(0.45f, percentile(0.005) / 255.0f);
    s.white = std::max(0.4f, white / 255.0f);
    if (s.white - s.black < 0.25f) s.black = std::max(0.0f, s.white - 0.25f); // ほとんど 1 色のページを引き伸ばさない
    s.valid = true;
    return s;
}

// === 変換の計算 ===

// 色の行列（行 = 出力の赤・緑・青、列 = 入力）
struct ColorMix { float m[3][3]; };

// 黄ばみ取りで各色に掛ける値
inline void PaperGain(const CorrectionParams& p, const PageStats& s, float (&g)[3])
{
    const float hi = std::max({ s.paper[0], s.paper[1], s.paper[2] });
    for (int c = 0; c < 3; c++)
        g[c] = s.valid && s.hasPaper && p.paper > 0 ? 1 + (hi / s.paper[c] - 1) * p.paper / 100.0f : 1.0f;
}

inline ColorMix BuildColorMix(const CorrectionParams& p, const PageStats& s)
{
    float gain[3];
    PaperGain(p, s, gain);
    const float luma[3] = { 0.299f, 0.587f, 0.114f };
    // 1 = そのまま、0 = 白黒、2 = とても鮮やか
    const float sat = p.tone != ToneColor ? 0.0f : 1 + p.saturation / 100.0f;
    ColorMix mix;
    for (int out = 0; out < 3; out++)
        for (int in = 0; in < 3; in++)
            mix.m[out][in] = (luma[in] * (1 - sat) + (out == in ? sat : 0)) * gain[in];
    return mix;
}

// 赤・緑・青ごとの明るさの変換表（それぞれ 256 個）
struct ToneTables { float t[3][256]; };

inline ToneTables BuildToneTables(const CorrectionParams& p, const PageStats& s)
{
    double lo = 0, hi = 1;
    if (s.valid && p.autoLevel > 0)
    {
        float gain[3];
        PaperGain(p, s, gain);
        const double before = LumaOf(s.paper[0], s.paper[1], s.paper[2]);
        const double after = LumaOf(s.paper[0] * gain[0], s.paper[1] * gain[1], s.paper[2] * gain[2]);
        const double white = std::min(1.0, s.white * (before > 0 ? after / before : 1.0)); // 黄ばみ取りで紙が明るくなった分
        lo = s.black * p.autoLevel / 100.0;
        hi = 1 - (1 - white) * p.autoLevel / 100.0;
    }
    const double inB = p.inBlack / 255.0, inW = std::max(p.inBlack + 1, p.inWhite) / 255.0;
    const double outB = p.outBlack / 255.0, outW = p.outWhite / 255.0;
    const double k = p.contrast >= 0 ? 1 + p.contrast / 50.0 : 1 + p.contrast / 100.0;
    const double t = p.temperature / 100.0;
    // 明るい側を削るだけにして、白い紙が色つきになる（白飛びで消えない）
    double tint[3] = { t < 0 ? 1 + 0.30 * t : 1, 1 - 0.10 * std::abs(t), t > 0 ? 1 - 0.40 * t : 1 };
    if (p.tone == ToneSepia) { tint[1] *= 0.89; tint[2] *= 0.70; }
    const CurveEval all(p.curve[0]);

    ToneTables out;
    for (int c = 0; c < 3; c++)
    {
        const CurveEval own(p.curve[c + 1]);
        for (int i = 0; i < 256; i++)
        {
            double v = i / 255.0;
            v = std::clamp((v - lo) / (hi - lo), 0.0, 1.0);
            v = std::clamp((v - inB) / (inW - inB), 0.0, 1.0);
            if (p.gamma != 100) v = std::pow(v, 100.0 / p.gamma);
            v = (v + p.brightness * 0.004 - 0.5) * k + 0.5;
            v = own(all(std::clamp(v, 0.0, 1.0)));
            if (p.invert) v = 1 - v;
            v = outB + v * (outW - outB);
            out.t[c][i] = (float)std::clamp(v * tint[c], 0.0, 1.0);
        }
    }
    return out;
}

// シャープの表。入力は (元 − ぼかし) / 2 + 0.5、出力は 足す量 / 2 + 0.5
inline std::vector<float> BuildSharpenTable(int amount, int threshold)
{
    std::vector<float> t(256);
    for (int i = 0; i < 256; i++)
    {
        const double d = (i / 255.0 - 0.5) * 2;
        const double over = std::max(0.0, std::abs(d) - threshold / 255.0);
        t[i] = (float)(std::clamp(over * amount / 100.0, 0.0, 1.0) * (d < 0 ? -0.5 : 0.5) + 0.5);
    }
    return t;
}

// === 保存の形: "auto=60;contrast=20;curve=0,0/128,150/255,255"（初期と違う物だけ） ===

inline std::wstring CorrectionToText(const CorrectionParams& p)
{
    const CorrectionParams def;
    std::wstring s;
    for (const auto& f : kCorrectionFields)
        if (p.*f.member != def.*f.member) s += (s.empty() ? L"" : L";") + std::wstring(f.name) + L"=" + std::to_wstring(p.*f.member);
    for (int i = 0; i < 4; i++)
    {
        if (p.curve[i].empty()) continue;
        s += (s.empty() ? L"" : L";") + std::wstring(kCurveNames[i]) + L"=";
        for (size_t n = 0; n < p.curve[i].size(); n++)
            s += (n ? L"/" : L"") + std::to_wstring(p.curve[i][n].x) + L"," + std::to_wstring(p.curve[i][n].y);
    }
    return s;
}

// 知らない名前・壊れた値は飛ばし、範囲に収める
inline CorrectionParams CorrectionFromText(const std::wstring& text)
{
    CorrectionParams p;
    for (size_t pos = 0; pos < text.size();)
    {
        size_t end = text.find(L';', pos);
        if (end == std::wstring::npos) end = text.size();
        const std::wstring item = text.substr(pos, end - pos);
        pos = end + 1;
        const size_t eq = item.find(L'=');
        if (eq == std::wstring::npos) continue;
        const std::wstring name = item.substr(0, eq), value = item.substr(eq + 1);
        for (const auto& f : kCorrectionFields)
        {
            if (name != f.name) continue;
            wchar_t* stop = nullptr;
            const long v = std::wcstol(value.c_str(), &stop, 10);
            if (stop != value.c_str()) p.*f.member = (int)std::clamp(v, (long)f.lo, (long)f.hi);
        }
        for (int i = 0; i < 4; i++)
        {
            if (name != kCurveNames[i]) continue;
            ToneCurve c;
            const wchar_t* s = value.c_str();
            while (*s && c.size() < 64)
            {
                wchar_t* stop = nullptr;
                const long x = std::wcstol(s, &stop, 10);
                if (stop == s || *stop != L',') break;
                s = stop + 1;
                const long y = std::wcstol(s, &stop, 10);
                if (stop == s) break;
                c.push_back({ (int)std::clamp(x, 0L, 255L), (int)std::clamp(y, 0L, 255L) });
                s = *stop == L'/' ? stop + 1 : stop;
            }
            p.curve[i] = NormalizeCurve(c);
        }
    }
    if (p.inWhite <= p.inBlack) { p.inBlack = 0; p.inWhite = 255; }
    return p;
}

// 最初から入っているプリセット（名前は文のキー）
struct BuiltinCorrection { const wchar_t* nameKey; const wchar_t* value; };
inline const BuiltinCorrection kBuiltinCorrections[] = {
    { L"corr.preset.line",   L"auto=70;sharpen=90;gamma=70" },
    { L"corr.preset.yellow", L"auto=85;paper=100;sharpen=40" },
    { L"corr.preset.dark",   L"auto=100;sharpen=30;gamma=120" },
    { L"corr.preset.night",  L"temperature=45;outwhite=185" },
};
