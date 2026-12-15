#include "Task2.h"
#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <chrono>
#include <iomanip>
#include <limits>
#include <ctime>
#include <tuple>
#include <algorithm>
#include <cctype>
#include <sstream>

using namespace std;

struct Date {
    int day;
    int month;
    int year;
};

struct Abonement {
    string fullName;
    Date purchaseDate;
    int validityMonths;
};

// Проверка високосного года
bool isLeapYear(int year) {
    return (year % 400 == 0) ||
           (year % 4 == 0 && year % 100 != 0);
}

int daysInMonth(int month, int year) {
    const int days[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    if (month == 2 && isLeapYear(year)) {
        return 29;
    }

    return days[month - 1];
}

bool isValidDate(const Date& date) {
    if (date.year < 1 || date.year > 9999 ||
        date.month < 1 || date.month > 12) {
        return false;
    }

    return date.day >= 1 &&
           date.day <= daysInMonth(date.month, date.year);
}

int compareDates(const Date& first, const Date& second) {
    if (tie(first.year, first.month, first.day) <
        tie(second.year, second.month, second.day)) {
        return -1;
    }

    if (tie(first.year, first.month, first.day) >
        tie(second.year, second.month, second.day)) {
        return 1;
    }

    return 0;
}

bool addMonths(const Date& date, int months,
               Date& result) {
    if (!isValidDate(date) || months <= 0) {
        return false;
    }

    int totalMonths =
        (date.year - 1) * 12 + date.month - 1;

    int maxMonths = 9999 * 12 - 1;

    if (months > maxMonths - totalMonths) {
        return false;
    }

    totalMonths += months;

    int newYear = totalMonths / 12 + 1;
    int newMonth = totalMonths % 12 + 1;
    int newDay = date.day;

    if (newDay > daysInMonth(newMonth, newYear)) {
        newDay = daysInMonth(newMonth, newYear);
    }

    result = {newDay, newMonth, newYear};

    return true;
}

Date getCurrentDate() {
    time_t currentTime = time(nullptr);
    tm localTime = {};

    localtime_r(&currentTime, &localTime);

    return {
        localTime.tm_mday,
        localTime.tm_mon + 1,
        localTime.tm_year + 1900
    };
}

void printDate(const Date& date) {
    cout << setfill('0')
         << setw(2) << date.day << "."
         << setw(2) << date.month << "."
         << setw(4) << date.year
         << setfill(' ');
}

bool readDate(const string& message, Date& date) {
    string line;
    char extra;

    while (true) {
        cout << message;

        if (!getline(cin, line)) {
            return false;
        }

        istringstream input(line);

        if (!(input >> date.day >> date.month >> date.year) ||
            (input >> extra)) {
            cout << "Введите дату в формате: день месяц год.\n";
            continue;
        }

        if (isValidDate(date)) {
            return true;
        }

        cout << "Некорректная дата. Повторите ввод.\n";
    }
}

bool readNumber(const string& message, int& number) {
    string line;
    char extra;

    while (true) {
        cout << message;

        if (!getline(cin, line)) {
            return false;
        }

        istringstream input(line);

        if ((input >> number) && !(input >> extra)) {
            return true;
        }

        cout << "Введите целое число.\n";
    }
}

bool isValidName(const string& name) {
    for (size_t i = 0; i < name.size(); i++) {
        if (!isspace(static_cast<unsigned char>(name[i]))) {
            return true;
        }
    }

    return false;
}

// Проверка окончания срока действия
bool isExpired(const Abonement& abonement,
               const Date& currentDate) {
    Date expirationDate;

    if (!addMonths(abonement.purchaseDate,
                   abonement.validityMonths,
                   expirationDate)) {
	    return false;
    }

    return compareDates(expirationDate, currentDate) < 0;
}

bool isSuitable(const Abonement& abonement,
                const Date& date1,
                const Date& date2,
                const Date& currentDate) {

    bool inRange =
        compareDates(abonement.purchaseDate, date1) >= 0 &&
        compareDates(abonement.purchaseDate, date2) <= 0;

    return inRange && isExpired(abonement, currentDate);
}

vector<Abonement> processData(
    const vector<Abonement>& data,
    size_t begin,
    size_t end,
    const Date& date1,
    const Date& date2,
    const Date& currentDate) {

    vector<Abonement> result;

    for (size_t i = begin; i < end; i++) {
        if (isSuitable(data[i], date1, date2, currentDate)) {
            result.push_back(data[i]);
        }
    }

    return result;
}

vector<Abonement> processParallel(
    const vector<Abonement>& data,
    int threadCount,
    const Date& date1,
    const Date& date2,
    const Date& currentDate) {

    vector<thread> threads;
    vector<vector<Abonement>> results(threadCount);

    size_t partSize = data.size() / threadCount;
    size_t remainder = data.size() % threadCount;

    size_t begin = 0;

    for (int i = 0; i < threadCount; i++) {
        size_t currentSize = partSize;

        if (static_cast<size_t>(i) < remainder) {
            currentSize++;
        }

        size_t end = begin + currentSize;

        threads.push_back(thread(
            [&, i, begin, end]() {
                results[i] = processData(
                    data,
                    begin,
                    end,
                    date1,
                    date2,
                    currentDate
                );
            }
        ));

        begin = end;
    }

    for (size_t i = 0; i < threads.size(); i++) {
        threads[i].join();
    }

    vector<Abonement> result;

    for (size_t i = 0; i < results.size(); i++) {
        result.insert(
            result.end(),
            results[i].begin(),
            results[i].end()
        );
    }

    return result;
}

bool compareResults(
    const vector<Abonement>& first,
    const vector<Abonement>& second) {

    if (first.size() != second.size()) {
        return false;
    }

    for (size_t i = 0; i < first.size(); i++) {
        if (first[i].fullName != second[i].fullName ||
            compareDates(first[i].purchaseDate,
                         second[i].purchaseDate) != 0 ||
            first[i].validityMonths != second[i].validityMonths) {
            return false;
        }
    }

    return true;
}

void printResults(const vector<Abonement>& result) {
    cout << "\nНайденные абонементы:\n";

    if (result.empty()) {
      cout << "Подходящих абонементов не найдено.\n";
      cout << "Количество найденных абонементов: 0\n";
      return;
  }

    for (size_t i = 0; i < result.size(); i++) {
        Date expirationDate;

        if (!addMonths(
                result[i].purchaseDate,
                result[i].validityMonths,
                expirationDate)) {
            continue;
        }

        cout << "\n" << i + 1 << ". "
             << result[i].fullName << "\n";

        cout << "Дата покупки: ";
        printDate(result[i].purchaseDate);

        cout << "\nСрок действия: "
             << result[i].validityMonths << " мес.\n";

        cout << "Дата окончания: ";
        printDate(expirationDate);

        cout << "\n";
    }

    cout << "\nКоличество найденных абонементов: "
         << result.size() << "\n";
}

void task2() {
    int dataSize;
    int threadCount;

    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    cout << "\nМногопоточная обработка данных\n\n";
    if (!readNumber("Размер массива: ", dataSize)) {
        return;
    }
    while (dataSize <= 0 || dataSize > 1000000) {
        cout << "Размер массива должен быть от 1 до 1000000.\n";

        if (!readNumber("Размер массива: ", dataSize)) {
            return;
        }
    }

   int maxThreads = min(dataSize, 256);

    if (!readNumber("Количество потоков: ", threadCount)) {
        return;
    }

    while (threadCount <= 0 || threadCount > maxThreads) {
        cout << "Количество потоков должно быть от 1 до "
             << maxThreads << ".\n";

        if (!readNumber("Количество потоков: ", threadCount)) {
            return;
        }
    }

    Date date1;
    Date date2;

    if (!readDate(
        "Начало периода (день месяц год): ", date1)) {
        return;
    }

    while (true) {
        if (!readDate(
            "Конец периода (день месяц год): ", date2)) {
            return;
        }

        if (compareDates(date1, date2) <= 0) {
            break;
        }

        cout << "Начало периода не может быть позже его окончания.\n";
    }

    vector<Abonement> data(dataSize);

    for (int i = 0; i < dataSize; i++) {
        cout << "\nАбонемент " << i + 1 << "\n";

        while (true) {
            cout << "ФИО обладателя: ";

            if (!getline(cin, data[i].fullName)) {
                return;
            }

            if (isValidName(data[i].fullName)) {
                break;
            }

            cout << "ФИО не должно быть пустым.\n";
        }

        if (!readDate(
            "Дата покупки (день месяц год): ",
            data[i].purchaseDate)) {
            return;
        }
	Date expirationDate;

        while (true) {
            if (!readNumber(
                "Срок действия (месяцев): ",
                data[i].validityMonths)) {
                return;
            }

            if (data[i].validityMonths <= 0) {
                cout << "Срок действия должен быть больше нуля.\n";
                continue;
            }

            if (!addMonths(
                data[i].purchaseDate,
                data[i].validityMonths,
                expirationDate)) {

                cout << "Слишком большой срок действия для этой даты.\n";
                continue;
            }

            break;
        }

            }

    Date currentDate = getCurrentDate();

    cout << "\nТекущая дата: ";
    printDate(currentDate);
    cout << "\n";

    // Последовательная обработка
    chrono::steady_clock::time_point startSequential =
        chrono::steady_clock::now();

    vector<Abonement> sequentialResult = processData(
        data,
        0,
        data.size(),
        date1,
        date2,
        currentDate
    );

    chrono::steady_clock::time_point endSequential =
        chrono::steady_clock::now();

    // Параллельная обработка
    chrono::steady_clock::time_point startParallel =
        chrono::steady_clock::now();

    vector<Abonement> parallelResult = processParallel(
        data,
        threadCount,
        date1,
        date2,
        currentDate
    );

    chrono::steady_clock::time_point endParallel =
        chrono::steady_clock::now();

    double sequentialTime =
        chrono::duration<double, milli>(
            endSequential - startSequential
        ).count();

    double parallelTime =
        chrono::duration<double, milli>(
            endParallel - startParallel
        ).count();

    cout << fixed << setprecision(4);

    cout << "\nРезультаты обработки:\n";

    cout << "Последовательная обработка: "
         << sequentialTime << " мс\n";

    cout << "Многопоточная обработка: "
         << parallelTime << " мс\n";

    cout << "Количество потоков: "
	    << threadCount << "\n";

    cout << "\nПроверка результатов: ";

    if (compareResults(sequentialResult, parallelResult)) {
        cout << "результаты совпадают.\n";
    } else {
        cout << "обнаружено несовпадение результатов!\n";
    }

    printResults(sequentialResult);
}
