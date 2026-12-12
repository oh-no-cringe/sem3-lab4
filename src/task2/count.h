#ifndef LR4_COUNT_H
#define LR4_COUNT_H

#include "product.h"
#include <regex>

std::int64_t count_one(const Product products[], int size,
                       const std::regex& pattern, bool matches[]);
std::int64_t count_threads(const Product products[], int size,
                           const std::regex& pattern, bool matches[], int count);

#endif
