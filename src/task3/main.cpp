#include "readers_writers.h"

#include <iostream>
#include <stdexcept>

using namespace std;

static int read_count(const char* prompt) {
    cout << prompt;
    int count;
    if (!(cin >> count) || count < 1 || count > 16) {
        throw invalid_argument("Укажи число участников от 1 до 16.");
    }
    return count;
}

int main() {
    try {
        int readers = read_count("Читателей (1..16): ");
        int writers = read_count("Писателей (1..16): ");
        cout << "Приоритет (1 — читатели, 2 — писатели): ";
        int mode;
        if (!(cin >> mode) || (mode != 1 && mode != 2)) {
            throw invalid_argument("Выбери 1 или 2.");
        }
        show_readers_writers(readers, writers, mode == 1);
    } catch (const exception& error) {
        cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
