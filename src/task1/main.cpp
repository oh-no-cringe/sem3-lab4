#include "race.h"

#include <iostream>

using namespace std;

int main() {
    int count;
    int symbols;
    cout << "Число потоков (1..16): ";
    if (!(cin >> count) || count < 1 || count > 16) {
        cerr << "Ошибка: введи число потоков от 1 до 16.\n";
        return 1;
    }
    cout << "Символов на поток (1..5000): ";
    if (!(cin >> symbols) || symbols < 1 || symbols > 5000) {
        cerr << "Ошибка: введи количество символов от 1 до 5000.\n";
        return 1;
    }

    try {
        show_races(count, symbols);
    } catch (const exception& error) {
        cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
