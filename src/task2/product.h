#ifndef LR4_PRODUCT_H
#define LR4_PRODUCT_H

#include <cstdint>
#include <string>

struct Product {
    std::string code;
    int amount;
    std::int64_t price;
};

#endif
