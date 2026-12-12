#include "race.h"
#include "../common/threads.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <random>
#include <vector>

using namespace std;

enum class Mode { Mutex,
    Semaphore, 
    Barrier,
    SpinLock,
    SpinWait,
    Monitor };

struct Step {
    int thread;
    char symbol;
};

class Semaphore {
    mutex guard;
    condition_variable ready;
    int permits = 1;

public:
    void enter() {
        unique_lock<mutex> lock(guard);
        ready.wait(lock, [&] { return permits > 0; });
        --permits;
    }

    void leave() {
        {
            lock_guard<mutex> lock(guard);
            ++permits;
        }
        ready.notify_one();
    }
};

class Barrier {
    mutex guard;
    condition_variable ready;
    int count;
    int arrived = 0;
    int round = 0;

public:
    explicit Barrier(int count) : count(count) {}

    void wait() {
        unique_lock<mutex> lock(guard);
        int current = round;
        ++arrived;
        if (arrived == count) {
            arrived = 0;
            ++round;
            ready.notify_all();
        } else {
            ready.wait(lock, [&] { return round != current; });
        }
    }
};

class SpinLock {
    atomic_flag busy = ATOMIC_FLAG_INIT;

public:
    void enter() {
        while (busy.test_and_set()) {
        }
    }

    void leave() {
        busy.clear();
    }
};

class SpinWait {
    atomic<int> next{0};
    atomic<int> turn{0};

public:
    void enter() {
        int ticket = next.fetch_add(1);
        while (turn.load() != ticket) {
            this_thread::yield();
        }
    }

    void leave() {
        turn.fetch_add(1);
    }
};

class Monitor {
    mutex guard;
    condition_variable ready;
    vector<Step>& log;
    int position = 0;

public:
    explicit Monitor(vector<Step>& log) : log(log) {}

    void add(Step step) {
        lock_guard<mutex> lock(guard);
        log[position] = step;
        ++position;
        if (position == static_cast<int>(log.size())) {
            ready.notify_all();
        }
    }

    void wait_end() {
        unique_lock<mutex> lock(guard);
        ready.wait(lock, [&] { return position == static_cast<int>(log.size()); });
    }
};

static double run_race(Mode mode, const vector<string>& input, vector<Step>& log) {
    mutex guard;
    Semaphore semaphore;
    Barrier barrier(static_cast<int>(input.size()));
    SpinLock spin_lock;
    SpinWait spin_wait;
    Monitor monitor(log);
    int position = 0;
    atomic<int> next{0};

    auto start = chrono::steady_clock::now();
    run_threads(static_cast<int>(input.size()), [&](int index) {
        for (char c : input[index]) {
            Step step{index + 1, c};
            switch (mode) {
                case Mode::Mutex: {
                    lock_guard<mutex> lock(guard);
                    log[position++] = step;
                    break;
                }
                case Mode::Semaphore:
                    semaphore.enter();
                    log[position++] = step;
                    semaphore.leave();
                    break;
                case Mode::Barrier:
                    log[next.fetch_add(1)] = step;
                    barrier.wait();
                    break;
                case Mode::SpinLock:
                    spin_lock.enter();
                    log[position++] = step;
                    spin_lock.leave();
                    break;
                case Mode::SpinWait:
                    spin_wait.enter();
                    log[position++] = step;
                    spin_wait.leave();
                    break;
                case Mode::Monitor:
                    monitor.add(step);
                    break;
            }
        }
        if (mode == Mode::Monitor) {
            monitor.wait_end();
        }
    });
    chrono::duration<double, milli> time = chrono::steady_clock::now() - start;
    return time.count();
}

static int check_race(const vector<string>& input, const vector<Step>& log) {
    vector<size_t> positions(input.size());
    int winner = 0;
    for (Step step : log) {
        if (step.thread < 1 || step.thread > static_cast<int>(input.size())) {
            throw logic_error("В журнале пропущен символ.");
        }
        int index = step.thread - 1;
        size_t& pos = positions[index];
        if (pos >= input[index].size() || input[index][pos] != step.symbol) {
            throw logic_error("Нарушен порядок символов потока.");
        }
        ++pos;
        if (winner == 0 && pos == input[index].size()) {
            winner = step.thread;
        }
    }
    return winner;
}

void show_races(int count, int symbols) {
    mt19937 generator(random_device{}());
    uniform_int_distribution<int> ascii(33, 126);
    vector<string> input(count, string(symbols, ' '));
    for (string& line : input) {
        for (char& c : line) {
            c = static_cast<char>(ascii(generator));
        }
    }

    cout << "Начало последовательностей потоков:\n";
    for (int i = 0; i < count; ++i) {
        cout << i + 1 << ": " << input[i].substr(0, 40) << '\n';
    }

    const Mode modes[] = {Mode::Mutex, Mode::Semaphore, Mode::Barrier,
                          Mode::SpinLock, Mode::SpinWait, Mode::Monitor};
    const char* names[] = {"Mutex", "Semaphore", "Barrier", "SpinLock", "SpinWait", "Monitor"};
    vector<Step> log(count * symbols);
    cout << fixed << setprecision(3);
    for (int i = 0; i < 6; ++i) {
        fill(log.begin(), log.end(), Step{});
        double time = run_race(modes[i], input, log);
        int winner = check_race(input, log);
        cout << '\n' << names[i] << ": " << time << " мс\n";
        cout << "Начало журнала [поток:символ]: ";
        for (size_t j = 0; j < log.size() && j < 20; ++j) {
            cout << '[' << log[j].thread << ':' << log[j].symbol << "] ";
        }
        cout << "\nПервым записал все свои символы поток " << winner << '\n';

        double times[5];
        for (double& sample : times) {
            fill(log.begin(), log.end(), Step{});
            sample = run_race(modes[i], input, log);
            check_race(input, log);
        }
        sort(times, times + 5);
        cout << "Бенчмарк (5 запусков): минимум " << times[0]
             << ", медиана " << times[2] << ", максимум " << times[4] << " мс\n";
    }
    cout << "\nЗамеры включают создание потоков, обработку и join. Вывод вне замера.\n";
    cout << "В режиме Barrier потоки ждут друг друга после каждого символа.\n";
}
