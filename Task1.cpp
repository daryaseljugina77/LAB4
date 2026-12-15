#include <iostream>
#include <iomanip>
#include <limits>
#include <algorithm>
#include <string>
#include <vector>
#include "Task1.h"
#include "Synchronization.h"

using namespace std;

static const string names[] = {
    "",
    "Без защиты",
    "Mutex",
    "Semaphore",
    "Barrier",
    "SpinLock",
    "SpinWait",
    "Monitor"
};

static int readNumber(const string& message,
                      int minValue, int maxValue) {
    int value;

    while (true) {
        cout << message;

        if (cin >> value) {
            if (value >= minValue && value <= maxValue) {
                return value;
            }
        }

        if (cin.eof()) {
            return -1;
        }

        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        cout << "Введите число от "
             << minValue << " до " << maxValue << ".\n";
    }
}

static bool checkResult(const vector<string>& data,
                        const RaceResult& result) {
    string expected;
    string actual = result.symbols;

    for (int i = 0; i < static_cast<int>(data.size()); i++) {
        expected += data[i];
    }

    sort(expected.begin(), expected.end());
    sort(actual.begin(), actual.end());

    return expected == actual;
}

static void printResult(const vector<string>& data,
                        int mode) {
    RaceResult result = runRace(data, mode);

    int threadCount = static_cast<int>(data.size());
    int symbolCount = static_cast<int>(data[0].size());
    int total = threadCount * symbolCount;

    cout << "\nРежим: " << names[mode] << '\n';

    if (total <= 500) {
        cout << "\nИсходные символы:\n";

        for (int i = 0; i < threadCount; i++) {
            cout << "Поток " << i + 1 << ": "
                 << data[i] << '\n';
        }

        cout << "\nРезультат: " << result.symbols << '\n';
    }

    cout << "\nПорядок завершения потоков: ";

    for (int i = 0; i < threadCount; i++) {
        cout << result.finishOrder[i] << ' ';
    }

    cout << "\nОжидалось символов: " << total;
    cout << "\nЗаписано символов: " << result.count;
    cout << "\nПотеряно символов: " << total - result.count;

    cout << "\nПроверка результата: "
         << (checkResult(data, result)
             ? "пройдена" : "не пройдена");

    cout << fixed << setprecision(4);
    cout << "\nВремя работы: "
         << result.time << " мс\n";
}

static void compare(const vector<string>& data,
                    int repeats) {
    int total = static_cast<int>(
        data.size() * data[0].size());

    cout << "\nКоличество повторений: " << repeats;
    cout << "\nКоличество символов: " << total << "\n\n";

    cout << "Режим          | Среднее, мс | Минимум, мс | "
         << "Максимум, мс | Верных запусков\n";

    cout << string(83, '-') << '\n';

    for (int mode = 1; mode <= 7; mode++) {
        double sum = 0;
        double minTime = numeric_limits<double>::max();
        double maxTime = 0;

        int correct = 0;

        for (int i = 0; i < repeats; i++) {
            RaceResult result = runRace(data, mode);

            sum += result.time;

            if (result.time < minTime) {
                minTime = result.time;
            }

            if (result.time > maxTime) {
                maxTime = result.time;
            }

            if (checkResult(data, result)) {
                correct++;
            }
        }

        cout << fixed << setprecision(4);

        if (mode == 1) {
            cout << "Без защиты     ";
        } else {
            cout << left << setw(15) << names[mode];
        }

        cout << "| " << right
             << setw(11) << sum / repeats
             << " | " << setw(11) << minTime
             << " | " << setw(12) << maxTime
             << " | " << correct << "/" << repeats
             << '\n';
    }
}

void task1() {
    while (true) {
        cout << "\n1. Без защиты\n";
        cout << "2. Mutex\n";
        cout << "3. Semaphore\n";
        cout << "4. Barrier\n";
	cout << "5. SpinLock\n";
        cout << "6. SpinWait\n";
        cout << "7. Monitor\n";
        cout << "8. Сравнение времени работы\n";
        cout << "0. Назад\n";

        int mode = readNumber(
            "\nВыберите режим: ", 0, 8);

        if (mode <= 0) {
            return;
        }

        int threadCount = readNumber(
            "Количество потоков: ", 1, 64);

        if (threadCount == -1) {
            return;
        }

        int symbolCount = readNumber(
            "Количество символов на поток: ", 1, 100000);

        if (symbolCount == -1) {
            return;
        }

        vector<string> data = generateSymbols(
            threadCount, symbolCount);

        if (mode == 8) {
            int repeats = readNumber(
                "Количество повторений: ", 1, 30);

            if (repeats == -1) {
                return;
            }

            compare(data, repeats);
        } else {
            printResult(data, mode);
        }
    }
}
