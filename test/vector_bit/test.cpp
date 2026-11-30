#include <vector_bit/vector_bit.h>

#include <iostream>
#include <vector>
#include <cassert>

#ifndef REQUIRE
    #define REQUIRE(_EXP_) (assert(_EXP_));
#endif


int main() {

    vector_bit *vbit = vector_bit_new();
    REQUIRE(vector_bit_length(vbit) == 0);

    vector_bit_free(vbit);
}
