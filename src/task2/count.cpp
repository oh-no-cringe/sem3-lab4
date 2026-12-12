#include "count.h"
#include "../common/threads.h"

using namespace std;

static int64_t count_part(const Product products[], int begin, int end,
                          const regex& pattern, bool matches[]) {
    int64_t sum = 0;
    for (int i = begin; i < end; ++i) {
        matches[i] = regex_match(products[i].code, pattern);
        if (matches[i]) {
            sum += products[i].amount * products[i].price;
        }
    }
    return sum;
}

int64_t count_one(const Product products[], int size, const regex& pattern, bool matches[]) {
    return count_part(products, 0, size, pattern, matches);
}

int64_t count_threads(const Product products[], int size, const regex& pattern,
                      bool matches[], int count) {
    auto sums = make_unique<int64_t[]>(count);
    run_threads(count, [&](int index) {
        int begin = size * index / count;
        int end = size * (index + 1) / count;
        sums[index] = count_part(products, begin, end, pattern, matches);
    });

    int64_t total = 0;
    for (int i = 0; i < count; ++i) {
        total += sums[i];
    }
    return total;
}
