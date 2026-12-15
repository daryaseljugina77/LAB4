#ifndef SYNCHRONIZATION_H
#define SYNCHRONIZATION_H

#include <atomic>
#include <mutex>
#include <condition_variable>
#include <string>
#include <vector>

class SpinLock {
private:
    std::atomic_flag flag = ATOMIC_FLAG_INIT;

public:
    void lock();
    void unlock();
};

class SpinWait {
public:
    void wait(const std::atomic<int>& turn, int value);
};

class Monitor {
private:
    std::mutex mtx;
    std::condition_variable cv;
    int turn;

public:
    Monitor();

    void write(std::vector<std::atomic<char>>& buffer,
               std::atomic<int>& position,
               char symbol,
               int id,
               int threadCount);
};

struct RaceResult {
    std::string symbols;
    std::vector<int> finishOrder;
    int count;
    double time;
};

std::vector<std::string> generateSymbols(
    int threadCount, int symbolCount);

RaceResult runRace(
    const std::vector<std::string>& data, int mode);

#endif
