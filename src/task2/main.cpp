#include "count.h"
#include "input.h"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace std;

static int read_number(const char* prompt, int low, int high) {
    cout << prompt;
    int number;
    if (!(cin >> number) || number < low || number > high) {
        throw invalid_argument("Введи целое число в указанном диапазоне.");
    }
    return number;
}

static void print_result(int64_t one, int64_t parallel, double one_ms, double parallel_ms) {
    cout << "Последовательно: ";
    print_money(one);
    cout << " | " << one_ms << " мс\n";
    cout << "Параллельно: ";
    print_money(parallel);
    cout << " | " << parallel_ms << " мс\n";
}

int main() {
    try {
        int size = read_number("Количество товаров (0..10000): ", 0, 10000);
        int count = read_number("Количество потоков (1..128): ", 1, 128);
        auto products = make_unique<Product[]>(size);
        read_products(products.get(), size);

        cout << "Регулярное выражение: ";
        string expression;
        if (!getline(cin >> ws, expression)) {
            throw invalid_argument("Не задано регулярное выражение.");
        }
        regex pattern(expression);
        auto one_matches = make_unique<bool[]>(size);
        auto parallel_matches = make_unique<bool[]>(size);

        auto start = chrono::steady_clock::now();
        int64_t one = count_one(products.get(), size, pattern, one_matches.get());
        chrono::duration<double, milli> one_time = chrono::steady_clock::now() - start;

        start = chrono::steady_clock::now();
        int64_t parallel = count_threads(products.get(), size, pattern, parallel_matches.get(), count);
        chrono::duration<double, milli> parallel_time = chrono::steady_clock::now() - start;

        print_products(products.get(), one_matches.get(), size);
        print_result(one, parallel, one_time.count(), parallel_time.count());
        if (one != parallel ||
            !equal(one_matches.get(), one_matches.get() + size, parallel_matches.get())) {
            cerr << "Результаты различаются.\n";
            return 1;
        }
        cout << "Результаты совпали.\n";
    } catch (const regex_error&) {
        cerr << "Ошибка: неправильное регулярное выражение.\n";
        return 1;
    } catch (const exception& error) {
        cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
