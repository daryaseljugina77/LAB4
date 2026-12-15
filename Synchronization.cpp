#include "Synchronization.h"
#include <thread>
#include <random>
#include <chrono>
#include <semaphore>
#include <barrier>

using namespace std;

void SpinLock::lock() {
    while (flag.test_and_set(memory_order_acquire)) {
    }
}

void SpinLock::unlock() {
    flag.clear(memory_order_release);
}

void SpinWait::wait(const atomic<int>& turn, int value) {
    while (turn.load() != value) {
        this_thread::yield();
    }
}

Monitor::Monitor() : turn(0) {
}

void Monitor::write(vector<atomic<char>>& buffer,
                    atomic<int>& position,
                    char symbol,
                    int id,
                    int threadCount) {
    unique_lock<mutex> lock(mtx);

    cv.wait(lock, [&]() {
        return turn == id;
    });

    int index = position.fetch_add(1);
    buffer[index].store(symbol);

    turn = (turn + 1) % threadCount;

    lock.unlock();
    cv.notify_all();
}

vector<string> generateSymbols(int threadCount,
                               int symbolCount) {
    vector<string> data(threadCount);

    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<int> dist(33, 126);

    for (int i = 0; i < threadCount; i++) {
        for (int j = 0; j < symbolCount; j++) {
            data[i] += static_cast<char>(dist(gen));
        }
    }

    return data;
}

RaceResult runRace(const vector<string>& data, int mode) {
    int threadCount = static_cast<int>(data.size());
    int symbolCount = static_cast<int>(data[0].size());
    int total = threadCount * symbolCount;

    vector<atomic<char>> buffer(total);
    vector<int> finishOrder(threadCount);
    vector<thread> threads;

    for (int i = 0; i < total; i++) {
        buffer[i].store('\0');
    }

    atomic<int> position(0);
    atomic<int> finished(0);
    atomic<int> turn(0);

    mutex mtx;
    counting_semaphore<2> sem(2);

    barrier<> startBarrier(threadCount + 1);
    barrier<> workBarrier(threadCount);

    SpinLock spinLock;
    SpinWait spinWait;
    Monitor monitor;

    threads.reserve(threadCount);

    chrono::steady_clock::time_point start =
        chrono::steady_clock::now();

    for (int i = 0; i < threadCount; i++) {
        threads.emplace_back([&, i]() {
            startBarrier.arrive_and_wait();

            for (int j = 0; j < symbolCount; j++) {
                char symbol = data[i][j];
                int index;

                switch (mode) {
                    // Без защиты общей позиции
                    case 1:
                        index = position.load();
                        this_thread::yield();
                        buffer[index].store(symbol);
                        position.store(index + 1);
                        break;

                    case 2: {
                        lock_guard<mutex> lock(mtx);

                        index = position.fetch_add(1);
                        buffer[index].store(symbol);
                        break;
                    }

                    case 3:
                        sem.acquire();

                        index = position.fetch_add(1);
                        buffer[index].store(symbol);

                        sem.release();
                        break;

                    case 4:
                        workBarrier.arrive_and_wait();

                        index = position.fetch_add(1);
                        buffer[index].store(symbol);
                        break;

                    case 5: {
                        lock_guard<SpinLock> lock(spinLock);

                        index = position.fetch_add(1);
                        buffer[index].store(symbol);
                        break;
                    }

                    case 6:
                        spinWait.wait(turn, i);

                        index = position.fetch_add(1);
                        buffer[index].store(symbol);

                        turn.store((i + 1) % threadCount);
                        break;

                    case 7:
			monitor.write(buffer, position,
                                      symbol, i, threadCount);
                        break;
                }
            }

            // Порядок завершения потоков
            int place = finished.fetch_add(1);
            finishOrder[place] = i + 1;
        });
    }

    startBarrier.arrive_and_wait();

    for (int i = 0; i < threadCount; i++) {
        threads[i].join();
    }

    chrono::steady_clock::time_point end =
        chrono::steady_clock::now();

    RaceResult result;

    result.count = 0;
    result.finishOrder = finishOrder;

    result.time =
        chrono::duration<double, milli>(end - start).count();

    for (int i = 0; i < total; i++) {
        char symbol = buffer[i].load();

        if (symbol != '\0') {
            result.symbols += symbol;
            result.count++;
        }
    }

    return result;
}
