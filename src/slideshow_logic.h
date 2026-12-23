#pragma once
// 自動ページ送りの判断（Windows に頼らない。試験 tests/test_slideshow_logic.cpp）

enum class SlideshowStep { Advance, Wait, Stop };

// 時間が来た時にどうするか。total=見られるファイルの数
// 一覧（本棚・フォルダの中身）を出している・動画や音声・見つからないファイルの表示中は送らずに待つ
inline SlideshowStep SlideshowDecide(int total, bool listShown, bool media, bool missing)
{
    if (total <= 0) return SlideshowStep::Stop;
    if (listShown || media || missing) return SlideshowStep::Wait;
    return SlideshowStep::Advance;
}

// 送った後に止めるか。位置が変わらなければ最後のページ（「端でループする」がオフ）
inline bool SlideshowReachedEnd(int before, int after) { return before >= 0 && before == after; }

// シャッフルで次に出す番号。r はくじの値（毎回まったくのランダム。同じ番号が続くこともある）
inline int SlideshowRandomIndex(int total, unsigned r) { return total <= 1 ? 0 : (int)(r % (unsigned)total); }

// 間隔の秒数を使える範囲に収める
inline int SlideshowClampSeconds(int s) { return s < 1 ? 1 : s > 600 ? 600 : s; }
