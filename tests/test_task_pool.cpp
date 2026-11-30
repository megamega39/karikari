#include <gtest/gtest.h>
#include "task_pool.h"
#include <atomic>
#include <stdexcept>

struct TaskPoolTest : ::testing::Test {
    void TearDown() override { TaskBeginShutdown(); EXPECT_TRUE(TaskWaitAll(5000)); TaskResetForTest(); }
};

TEST_F(TaskPoolTest, RunsAllTasks) {
    std::atomic<int> n{0};
    for (int i = 0; i < 1000; i++)
        ASSERT_TRUE(TaskSubmit([](void* p) { ++*static_cast<std::atomic<int>*>(p); }, &n));
    EXPECT_TRUE(TaskWaitAll(10000));
    EXPECT_EQ(n.load(), 1000);
}

TEST_F(TaskPoolTest, WaitsForRunningTask) {
    std::atomic<bool> done{false};
    ASSERT_TRUE(TaskSubmit([](void* p) { Sleep(300); static_cast<std::atomic<bool>*>(p)->store(true); }, &done));
    Sleep(50); // 開始を待つ
    TaskBeginShutdown();
    EXPECT_TRUE(TaskWaitAll(5000));
    EXPECT_TRUE(done.load());
}

TEST_F(TaskPoolTest, TimesOutThenFinishes) {
    ASSERT_TRUE(TaskSubmit([](void*) { Sleep(400); }, nullptr));
    Sleep(50);
    EXPECT_FALSE(TaskWaitAll(50));
    EXPECT_TRUE(TaskWaitAll(5000));
}

TEST_F(TaskPoolTest, RejectsAfterShutdown) {
    TaskBeginShutdown();
    EXPECT_TRUE(TaskIsShuttingDown());
    EXPECT_FALSE(TaskSubmit([](void*) {}, nullptr));
}

TEST_F(TaskPoolTest, ExceptionDoesNotEscape) {
    ASSERT_TRUE(TaskSubmit([](void*) { throw std::runtime_error("x"); }, nullptr));
    EXPECT_TRUE(TaskWaitAll(5000));
}
