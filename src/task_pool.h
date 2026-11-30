#pragma once
#include <windows.h>

// バックグラウンド処理の投入と、終了時の待ち合わせ。
// スレッドプールへ直接投入すると終了時に待てず、使用中の資源を解放してしまうため、必ずここを通す。

using TaskFn = void (*)(void* ctx);

// fn(ctx) をスレッドプールで実行する。失敗または終了処理中なら false（ctx は呼び出し側が解放する）。
// 投入後に終了処理へ入った場合、未開始の fn は実行されない（ctx はプロセス終了に任せる）。
bool TaskSubmit(TaskFn fn, void* ctx);

// 終了処理に入ったか。長い処理はこれを見て早めに抜ける
bool TaskIsShuttingDown();

// 新規受付を止める。以後 TaskIsShuttingDown() は true
void TaskBeginShutdown();

// 実行中の処理がすべて終わるのを待つ。時間内に終われば true
bool TaskWaitAll(DWORD timeoutMs);

// テスト用: 受付を再開する
void TaskResetForTest();
