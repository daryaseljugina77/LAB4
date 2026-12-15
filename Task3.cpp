#include "Task3.h"
#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <iomanip>
#include <limits>
#include <sstream>
#include <functional>
#include <system_error>

using namespace std;

static bool readNumber(const string& message,
                       int& number,
                       int minValue,
                       int maxValue) {
    string line;
    char extra;

    while (true) {
        cout << message;

        if (!getline(cin, line)) {
            return false;
        }

        istringstream input(line);

        if ((input >> number) &&
            !(input >> extra) &&
            number >= minValue &&
            number <= maxValue) {
            return true;
        }

        cout << "Введите целое число от "
             << minValue << " до "
             << maxValue << ".\n";
    }
}

class Banker {
private:
    int processCount;
    int resourceCount;

    vector<int> total;
    vector<int> available;

    vector<vector<int>> maximum;
    vector<vector<int>> allocation;
    vector<vector<int>> need;

    vector<bool> completed;

    mutex mtx;

    // Поиск безопасной последовательности
    bool checkSafety(vector<int>& sequence) const {
        vector<int> work = available;
        vector<bool> finish = completed;

        sequence.clear();

        bool found = true;

        while (found) {
            found = false;

            for (int i = 0; i < processCount; i++) {
                if (finish[i]) {
                    continue;
                }

                bool canFinish = true;

                for (int j = 0; j < resourceCount; j++) {
                    if (need[i][j] > work[j]) {
                        canFinish = false;
                        break;
                    }
                }

                if (canFinish) {
                    for (int j = 0; j < resourceCount; j++) {
                        work[j] += allocation[i][j];
                    }

                    finish[i] = true;
                    sequence.push_back(i);
                    found = true;
                }
            }
        }

        for (int i = 0; i < processCount; i++) {
            if (!finish[i]) {
                return false;
            }
        }

        return true;
    }

    void printSequence(const vector<int>& sequence) const {
        if (sequence.empty()) {
            cout << "Все процессы завершены.\n";
            return;
        }

        cout << "Безопасная последовательность: ";

        for (size_t i = 0; i < sequence.size(); i++) {
            cout << "P" << sequence[i] + 1;

            if (i + 1 < sequence.size()) {
                cout << " -> ";
            }
        }

        cout << "\n";
    }

    void printVector(const vector<int>& values) const {
        for (int j = 0; j < resourceCount; j++) {
            cout << setw(8) << values[j];
        }

        cout << "\n";
    }

    void printMatrix(const string& title,
                     const vector<vector<int>>& matrix) const {
        cout << "\n" << title << "\n";

        cout << setw(10) << " ";

        for (int j = 0; j < resourceCount; j++) {
            cout << setw(8)
                 << ("R" + to_string(j + 1));
        }

        cout << "\n";

        for (int i = 0; i < processCount; i++) {
            cout << setw(10)
                 << ("P" + to_string(i + 1));

            printVector(matrix[i]);
        }
    }

public:
    Banker(int processes, int resources)
        : processCount(processes),
          resourceCount(resources),
          total(resources, 0),
          available(resources, 0),
          maximum(processes, vector<int>(resources, 0)),
          allocation(processes, vector<int>(resources, 0)),
          need(processes, vector<int>(resources, 0)),
          completed(processes, false) {
    }

    bool readData() {
        cout << "\nОбщее количество ресурсов:\n";

        for (int j = 0; j < resourceCount; j++) {
		if (!readNumber(
                "Ресурс R" + to_string(j + 1) + ": ",
                total[j], 0, 1000000)) {
                return false;
            }
        }

        available = total;

        cout << "\nМаксимальные потребности процессов:\n";

        for (int i = 0; i < processCount; i++) {
            cout << "\nПроцесс P" << i + 1 << "\n";

            for (int j = 0; j < resourceCount; j++) {
                if (!readNumber(
                    "Ресурс R" + to_string(j + 1) + ": ",
                    maximum[i][j], 0, total[j])) {
                    return false;
                }
            }
        }

        cout << "\nВыделенные ресурсы:\n";

        for (int i = 0; i < processCount; i++) {
            cout << "\nПроцесс P" << i + 1 << "\n";

            for (int j = 0; j < resourceCount; j++) {
                int maxValue = maximum[i][j];

                if (available[j] < maxValue) {
                    maxValue = available[j];
                }

                if (!readNumber(
                    "Ресурс R" + to_string(j + 1) + ": ",
                    allocation[i][j], 0, maxValue)) {
                    return false;
                }

                available[j] -= allocation[i][j];

                need[i][j] =
                    maximum[i][j] - allocation[i][j];
            }
        }

        return true;
    }

    void printState() {
        lock_guard<mutex> lock(mtx);

        cout << "\nТекущее состояние системы\n";

        cout << "\nВсего ресурсов:\n";
        printVector(total);

        cout << "\nДоступные ресурсы:\n";
        printVector(available);

        printMatrix("Максимальные потребности:", maximum);
        printMatrix("Выделенные ресурсы:", allocation);
        printMatrix("Оставшиеся потребности:", need);

        cout << "\nСостояние процессов:\n";

        for (int i = 0; i < processCount; i++) {
            cout << "P" << i + 1 << ": "
                 << (completed[i]
                     ? "завершён" : "не завершён")
                 << "\n";
        }
    }

    void printSafety() {
        lock_guard<mutex> lock(mtx);

        vector<int> sequence;

        if (checkSafety(sequence)) {
            cout << "\nСостояние системы безопасное.\n";
            printSequence(sequence);
        } else {
            cout << "\nСостояние системы небезопасное.\n";
            cout << "Безопасная последовательность не найдена.\n";
        }
    }

    void requestResources(int process,
                          const vector<int>& request) {
        lock_guard<mutex> lock(mtx);

        cout << "\nЗапрос процесса P"
             << process + 1 << "\n";

        cout << "Запрашиваемые ресурсы:\n";
        printVector(request);

        if (completed[process]) {
            cout << "Отказ: процесс уже завершён.\n";
            return;
        }

        for (int j = 0; j < resourceCount; j++) {
            if (request[j] > need[process][j]) {
                cout << "Отказ: запрос превышает "
                     << "оставшуюся потребность.\n";
                return;
            }
        }

        for (int j = 0; j < resourceCount; j++) {
            if (request[j] > available[j]) {
                cout << "Отказ: недостаточно доступных ресурсов.\n";
                return;
            }
        }

        // Предварительное выделение ресурсов
        for (int j = 0; j < resourceCount; j++) {
            available[j] -= request[j];
            allocation[process][j] += request[j];
            need[process][j] -= request[j];
        }

        vector<int> sequence;

        if (checkSafety(sequence)) {
            cout << "Запрос удовлетворён.\n";
            cout << "Состояние системы безопасное.\n";

            printSequence(sequence);
        } else {
            // Возвращаем прежнее состояние
            for (int j = 0; j < resourceCount; j++) {
                available[j] += request[j];
                allocation[process][j] -= request[j];
		need[process][j] += request[j];
            }

            cout << "Отказ: состояние стало бы небезопасным.\n";
            cout << "Выделение ресурсов отменено.\n";
        }
    }

    void finishProcess(int process) {
        lock_guard<mutex> lock(mtx);

        if (completed[process]) {
            cout << "Процесс уже завершён.\n";
            return;
        }

        for (int j = 0; j < resourceCount; j++) {
            if (need[process][j] != 0) {
                cout << "Процесс не получил все необходимые ресурсы.\n";
                return;
            }
        }

        // Освобождение ресурсов процесса
        for (int j = 0; j < resourceCount; j++) {
            available[j] += allocation[process][j];

            allocation[process][j] = 0;
            maximum[process][j] = 0;
            need[process][j] = 0;
        }

        completed[process] = true;

        cout << "Процесс P" << process + 1
             << " завершён.\n";

        cout << "Ресурсы возвращены системе.\n";
    }
};

struct ResourceRequest {
    int process;
    vector<int> resources;
};

static bool readRequest(ResourceRequest& request,
                        int processCount,
                        int resourceCount) {
    if (!readNumber(
        "Номер процесса: ",
        request.process, 1, processCount)) {
        return false;
    }

    request.process--;

    request.resources.resize(resourceCount);

    for (int j = 0; j < resourceCount; j++) {
        if (!readNumber(
            "Количество ресурса R" +
            to_string(j + 1) + ": ",
            request.resources[j], 0, 1000000)) {
            return false;
        }
    }

    return true;
}

static void processRequests(
    Banker& banker,
    const vector<ResourceRequest>& requests) {

    vector<thread> threads;
    threads.reserve(requests.size());

    try {
        for (size_t i = 0; i < requests.size(); i++) {
            threads.emplace_back(
                &Banker::requestResources,
                &banker,
                requests[i].process,
                cref(requests[i].resources)
            );
        }
    } catch (const system_error&) {
        for (size_t i = 0; i < threads.size(); i++) {
            threads[i].join();
        }

        cout << "Не удалось создать все потоки.\n";
        cout << "Обработано запросов: "
             << threads.size() << "\n";

        return;
    }

    for (size_t i = 0; i < threads.size(); i++) {
        threads[i].join();
    }

    cout << "\nВсе запросы обработаны.\n";
}

void task3() {
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    int processCount;
    int resourceCount;

    cout << "\nАлгоритм банкира\n\n";

    if (!readNumber(
        "Количество процессов: ",
        processCount, 1, 100)) {
        return;
    }

    if (!readNumber(
        "Количество типов ресурсов: ",
        resourceCount, 1, 20)) {
        return;
    }

    Banker banker(processCount, resourceCount);

    if (!banker.readData()) {
        return;
    }

    banker.printState();
    banker.printSafety();

    while (true) {
        cout << "\n1. Вывести состояние системы\n";
        cout << "2. Проверить безопасность системы\n";
        cout << "3. Запросить ресурсы\n";
        cout << "4. Обработать запросы в нескольких потоках\n";
        cout << "5. Завершить процесс\n";
        cout << "0. Назад\n";

        int mode;

        if (!readNumber(
            "\nВыберите действие: ", mode, 0, 5)) {
            return;
        }

        switch (mode) {
            case 1:
                banker.printState();
                break;

            case 2:
                banker.printSafety();
                break;

            case 3: {
                ResourceRequest request;

                if (!readRequest(
                    request, processCount, resourceCount)) {
                    return;
                }

                banker.requestResources(request.process, request.resources);

                break;
            }

            case 4: {
                int requestCount;

                if (!readNumber(
                    "Количество запросов: ",
                    requestCount, 1, 100)) {
                    return;
                }

                vector<ResourceRequest> requests(requestCount);

                for (int i = 0; i < requestCount; i++) {
                    cout << "\nЗапрос " << i + 1 << "\n";

                    if (!readRequest(
                        requests[i],
                        processCount,
                        resourceCount)) {
                        return;
                    }
                }

                processRequests(banker, requests);

                break;
            }

            case 5: {
                int process;

                if (!readNumber(
                    "Номер процесса: ",
                    process, 1, processCount)) {
                    return;
                }

                banker.finishProcess(process - 1);

                break;
            }

            case 0:
                return;
        }
    }
}
