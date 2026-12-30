#pragma once
// 動画・音声が終わった後の動き（Windows に頼らない。試験 tests/test_media_repeat.cpp）

enum class MediaRepeat { Off, One, Next }; // 止まる / 1 本を繰り返す / 次の動画・音声へ

// ボタンを押した時の次の状態
inline MediaRepeat NextMediaRepeat(MediaRepeat r)
{
    return r == MediaRepeat::Off ? MediaRepeat::One : r == MediaRepeat::One ? MediaRepeat::Next : MediaRepeat::Off;
}

// 並び順で current の次にある動画・音声の番号。間の画像は飛ばす。無ければ -1（1 本しか無い時も）。
// wrap: 最後まで来たら最初へ戻る
template <typename IsMedia>
int NextMediaIndex(int current, int total, bool wrap, IsMedia isMedia)
{
    if (current < 0 || current >= total) return -1;
    for (int i = current + 1; i < total; i++) if (isMedia(i)) return i;
    if (wrap) for (int i = 0; i < current; i++) if (isMedia(i)) return i;
    return -1;
}
