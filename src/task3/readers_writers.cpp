#include "readers_writers.h"
#include "../common/threads.h"

#include <chrono>
#include <iostream>
#include <vector>

using namespace std;

struct Event {
    bool reader;
    int number;
    int active_readers;
    int value;
};

class Storage {
    mutex guard;
    condition_variable ready;
    bool readers_first;
    int reading = 0;
    int waiting_readers = 0;
    int waiting_writers = 0;

    // Начальная запись заняла ресурс. Сначала собираем обе группы в очереди.
    bool writing = true;
    int value = 0;
    vector<Event> events;

public:
    Storage(bool readers_first, int count) : readers_first(readers_first) {
        events.reserve(count);
    }

    void open(int count) {
        unique_lock<mutex> lock(guard);
        ready.wait(lock, [&] { return waiting_readers + waiting_writers == count; });
        writing = false;
        lock.unlock();
        ready.notify_all();
    }

    void read(int number) {
        {
            unique_lock<mutex> lock(guard);
            ++waiting_readers;
            ready.notify_all();
            ready.wait(lock, [&] {
                return !writing && (readers_first || waiting_writers == 0);
            });
            --waiting_readers;
            ++reading;
            events.push_back({true, number, reading, value});
        }

        // Задержка изображает чтение и делает одновременных читателей заметными.
        this_thread::sleep_for(chrono::milliseconds(15));

        {
            lock_guard<mutex> lock(guard);
            --reading;
        }
        ready.notify_all();
    }

    void write(int number) {
        {
            unique_lock<mutex> lock(guard);
            ++waiting_writers;
            ready.notify_all();
            ready.wait(lock, [&] {
                return !writing && reading == 0 && (!readers_first || waiting_readers == 0);
            });
            --waiting_writers;
            writing = true;
        }

        // Пока writing == true, остальные участники ждут.
        ++value;
        this_thread::sleep_for(chrono::milliseconds(15));

        {
            lock_guard<mutex> lock(guard);
            events.push_back({false, number, 0, value});
            writing = false;
        }
        ready.notify_all();
    }

    void print() const {
        for (const Event& event : events) {
            if (event.reader) {
                cout << "Читатель " << event.number << " прочитал " << event.value
                     << " | одновременно читают: " << event.active_readers << '\n';
            } else {
                cout << "Писатель " << event.number << " записал " << event.value << '\n';
            }
        }
        cout << "Итоговое значение: " << value << '\n';
    }
};

void show_readers_writers(int readers, int writers, bool readers_first) {
    cout << "Приоритет ";
    if (readers_first) {
        cout << "читателей\n";
    } else {
        cout << "писателей\n";
    }
    cout << "Начальное значение: 0. Все участники ждут освобождения ресурса.\n";

    int count = readers + writers;
    Storage storage(readers_first, count);
    run_threads(count + 1, [&](int index) {
        if (index == 0) {
            storage.open(count);
        } else if (index <= readers) {
            storage.read(index);
        } else {
            storage.write(index - readers);
        }
    });
    storage.print();
}
