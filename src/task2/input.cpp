#include "input.h"

#include <iomanip>
#include <iostream>
#include <stdexcept>

using namespace std;

static int64_t read_price(const string& price) {
    int64_t rubles = 0;
    int kopecks = 0;
    int digits = 0;
    bool dot = false;
    if (price.empty() || price[0] < '0' || price[0] > '9') {
        throw invalid_argument("Укажи цену от 0 до 1000000 рублей.");
    }

    for (char c : price) {
        if (c == '.' && !dot) {
            dot = true;
        } else if (c < '0' || c > '9') {
            throw invalid_argument("Цена вводится числом, например 12.50.");
        } else if (dot) {
            ++digits;
            if (digits > 2) {
                throw invalid_argument("После точки допускается до двух цифр.");
            }
            kopecks = kopecks * 10 + (c - '0');
        } else {
            rubles = rubles * 10 + (c - '0');
            if (rubles > 1000000) {
                throw invalid_argument("Цена превышает 1000000 рублей.");
            }
        }
    }

    if (dot && digits == 0) {
        throw invalid_argument("После точки нужна дробная часть цены.");
    }
    if (digits == 1) {
        kopecks *= 10;
    }
    if (rubles == 1000000 && kopecks != 0) {
        throw invalid_argument("Цена превышает 1000000 рублей.");
    }
    return rubles * 100 + kopecks;
}

void read_products(Product products[], int size) {
    cout << "Введи для каждого товара: код количество цена_в_рублях\n";
    for (int i = 0; i < size; ++i) {
        string price;
        Product& product = products[i];
        if (!(cin >> product.code >> product.amount >> price) ||
            product.amount < 0 || product.amount > 1000000) {
            throw invalid_argument("Нужны код, количество от 0 до 1000000 и цена.");
        }
        product.price = read_price(price);
    }
}

void print_money(int64_t money) {
    cout << money / 100 << '.' << setw(2) << setfill('0') << money % 100
         << setfill(' ') << " руб.";
}

void print_products(const Product products[], const bool matches[], int size) {
    cout << "Подходящие товары:\n";
    bool found = false;
    for (int i = 0; i < size; ++i) {
        if (matches[i]) {
            found = true;
            const Product& product = products[i];
            cout << product.code << ": " << product.amount << " × ";
            print_money(product.price);
            cout << " = ";
            print_money(product.amount * product.price);
            cout << '\n';
        }
    }
    if (!found) {
        cout << "Совпадений нет.\n";
    }
}
