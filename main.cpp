#include <iostream>
#include <limits>
#include "Task1.h"
#include "Task2.h"
#include "Task3.h"

using namespace std;

int main() {
    int task;

    while (true) {
        cout << "\n1. Примитивы синхронизации\n";
        cout << "2. Многопоточная обработка данных\n";
        cout << "3. Алгоритм банкира\n";
        cout << "0. Выход\n";

        cout << "\nВыберите задание: ";

        if (!(cin >> task)) {
            if (cin.eof()) {
                return 0;
            }

            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            cout << "Введите номер задания.\n";
            continue;
        }

        switch (task) {
            case 1:
                task1();
                break;

            case 2:
                task2();
                break;

            case 3:
                task3();
                break;

            case 0:
                return 0;

            default:
                cout << "Такого задания нет.\n";
        }
    }
}
