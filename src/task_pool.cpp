#include "task_pool.h"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>

static std::mutex g_taskMutex;
static std::condition_variable g_taskDone;
static int g_taskCount = 0;                     // 投入済みで未完了の数（g_taskMutex で保護）
static std::atomic<bool> g_taskShutdown{false}; // 変更は g_taskMutex 内。参照はロック不要

namespace {
struct TaskItem { TaskFn fn; void* ctx; };
}

static void FinishTask()
{
    std::lock_guard<std::mutex> lock(g_taskMutex);
    if (--g_taskCount == 0) g_taskDone.notify_all();
}

static void CALLBACK TaskCallback(PTP_CALLBACK_INSTANCE, PVOID p)
{
    TaskItem item = *static_cast<TaskItem*>(p);
    delete static_cast<TaskItem*>(p);
    if (!g_taskShutdown.load())
    {
        // 壊れたファイル等による例外（メモリ不足など）でプロセスを落とさない
        try { item.fn(item.ctx); } catch (...) {}
    }
    FinishTask();
}

bool TaskSubmit(TaskFn fn, void* ctx)
{
    auto* item = new TaskItem{ fn, ctx };
    {
        std::lock_guard<std::mutex> lock(g_taskMutex);
        if (g_taskShutdown.load()) { delete item; return false; }
        ++g_taskCount;
    }
    if (TrySubmitThreadpoolCallback(TaskCallback, item, nullptr)) return true;
    delete item;
    FinishTask();
    return false;
}

bool TaskIsShuttingDown() { return g_taskShutdown.load(); }

void TaskBeginShutdown()
{
    std::lock_guard<std::mutex> lock(g_taskMutex);
    g_taskShutdown.store(true);
}

bool TaskWaitAll(DWORD timeoutMs)
{
    std::unique_lock<std::mutex> lock(g_taskMutex);
    return g_taskDone.wait_for(lock, std::chrono::milliseconds(timeoutMs), [] { return g_taskCount == 0; });
}

void TaskResetForTest()
{
    std::lock_guard<std::mutex> lock(g_taskMutex);
    g_taskShutdown.store(false);
}
