#ifndef LOCKPROFILER_H
#define LOCKPROFILER_H

#include <mutex>
#include <thread>
#include <unordered_map>
#include <string>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include "StackWalker.h"

class LockInfo {
public:
    std::string stackTrace;
    std::atomic<int> contentionCount{0};
    std::atomic<int64_t> totalWaitTime{0};
    std::thread::id ownerThreadId;
    std::chrono::high_resolution_clock::time_point acquisitionTime;
    bool isLocked{false};

    LockInfo() = default;
};

class LockProfiler {
private:
    static LockProfiler* instance;
    std::unordered_map<const void*, LockInfo> lockMap;
    std::mutex mapMutex;
    std::thread profilerThread;
    std::atomic<bool> isRunning{false};
    std::condition_variable stopCondition;
    std::mutex stopMutex;
    const int SAMPLE_INTERVAL_MS = 1; // 1ms = 1000Hz

    LockProfiler();
    ~LockProfiler();

    void profilerLoop();
    void sampleLocks();
    void analyzeContention();

public:
    static LockProfiler* getInstance();

    void start();
    void stop();

    void recordLockAcquisition(const void* lockAddress);
    void recordLockRelease(const void* lockAddress);
    void recordWaitStart(const void* lockAddress);
    void recordWaitEnd(const void* lockAddress, int64_t waitTime);

    void exportFlamegraph(const std::string& filename = "flamegraph.json");
};

// 包装 std::mutex 以支持分析
class ProfiledMutex {
private:
    std::mutex mutex;
    const void* address;

public:
    ProfiledMutex() : address(this) {}

    void lock() {
        LockProfiler::getInstance()->recordWaitStart(address);
        auto startTime = std::chrono::high_resolution_clock::now();
        mutex.lock();
        auto endTime = std::chrono::high_resolution_clock::now();
        auto waitTime = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime).count();
        LockProfiler::getInstance()->recordWaitEnd(address, waitTime);
        LockProfiler::getInstance()->recordLockAcquisition(address);
    }

    void unlock() {
        LockProfiler::getInstance()->recordLockRelease(address);
        mutex.unlock();
    }

    bool try_lock() {
        if (mutex.try_lock()) {
            LockProfiler::getInstance()->recordLockAcquisition(address);
            return true;
        }
        return false;
    }
};

#endif // LOCKPROFILER_H