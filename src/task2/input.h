#ifndef LR4_PRODUCT_INPUT_H
#define LR4_PRODUCT_INPUT_H

#include "product.h"

void read_products(Product products[], int size);
void print_products(const Product products[], const bool matches[], int size);
void print_money(std::int64_t money);

#endif
