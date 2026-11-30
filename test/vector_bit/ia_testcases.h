
#include <stdio.h>
static void test_bit_capacity_index_state(vector_bit *vct, uint64_t expected_length, uint64_t min_capacity) {
    REQUIRE(vector_bit_length(vct) == expected_length);
    REQUIRE(vector_bit_capacity(vct) >= min_capacity);
    REQUIRE(vector_bit_capacity(vct) >= 8);
    REQUIRE(vector_bit_capacity(vct) % 8 == 0);
    REQUIRE(vct->bit_capacity == vector_bit_capacity(vct));
    REQUIRE(vct->bit_idx == expected_length);

    if (expected_length == 0) {
        REQUIRE(vector_bit_is_empty(vct));
        REQUIRE(vector_bit_last_bit_idx(vct) == 0);
        REQUIRE(vector_bit_last_element_byte_idx(vct) == 0);
        REQUIRE(vector_bit_effective_byte_size(vct) == 0);
        REQUIRE(vector_bit_padding_bits(vct) == 0);
    } else {
        REQUIRE(!vector_bit_is_empty(vct));
        REQUIRE(vector_bit_last_bit_idx(vct) == expected_length - 1);
        REQUIRE(vector_bit_last_element_byte_idx(vct) == (expected_length - 1) / 8);
        REQUIRE(vector_bit_effective_byte_size(vct) == (expected_length + 7) / 8);
        uint64_t rem = expected_length % 8;
        REQUIRE(vector_bit_padding_bits(vct) == (rem == 0 ? 0 : 8 - rem));
    }
}

static void test_bit_capacity_and_index_torture(void) {
    {
        vector_bit *vct = vector_bit_new();
        test_bit_capacity_index_state(vct, 0, 8);
        vector_bit_free(vct);
    }

    {
        vector_bit *vct = vector_bit_new();
        const uint64_t boundaries[] = {
            0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 15, 16, 17, 23, 24, 25,
            31, 32, 33, 63, 64, 65, 127, 128, 129, 255, 256, 257, 511,
            512, 513, 1000, 1001, 1007, 1008, 1009, 2000, 2001, 4095,
            4096, 4097, 10000, 10001, 16383, 16384, 16385, 100000,
            100001, 131071, 131072, 131073
        };

        for (size_t k = 0; k < sizeof(boundaries) / sizeof(boundaries[0]); ++k) {
            uint64_t target = boundaries[k];

            while (vector_bit_length(vct) < target) {
                uint64_t len = vector_bit_length(vct);
                uint8_t value = (uint8_t)(len & 1);

                REQUIRE(vector_bit_push(vct, value));
                test_bit_capacity_index_state(vct, len + 1, len + 1);
                REQUIRE(vector_bit_access(vct, len) == value);
                REQUIRE(vector_bit_back(vct) == value);
            }

            test_bit_capacity_index_state(vct, target, target);

            while (vector_bit_length(vct) > 0) {
                uint64_t len = vector_bit_length(vct);
                uint8_t expected = (uint8_t)((len - 1) & 1);


                //printf("len: %zu, expected: %hhu, back: %hhu, %hhu\n", len, expected, vector_bit_back(vct), vector_bit_access(vct, vct->bit_idx - 1));

                bool res = vector_bit_pop(vct);

                //printf("expected:%d == res:%d\n", expected, res);

                REQUIRE(res == expected);
                test_bit_capacity_index_state(vct, len - 1, len - 1);
            }
        }

        vector_bit_free(vct);
    }

    {
        vector_bit *vct = vector_bit_new();

        test_bit_capacity_index_state(vct, 0, 8);

        vector_bit_resize(vct, 1);
        test_bit_capacity_index_state(vct, 0, 8);
        REQUIRE(vector_bit_capacity(vct) >= 1);

        vector_bit_resize(vct, 12);
        test_bit_capacity_index_state(vct, 0, 12);
        REQUIRE(vector_bit_capacity(vct) >= 12);

        vector_bit_resize(vct, 100);
        test_bit_capacity_index_state(vct, 0, 100);
        REQUIRE(vector_bit_capacity(vct) >= 100);

        REQUIRE(vector_bit_push(vct, 1));
        test_bit_capacity_index_state(vct, 1, 100);

        vector_bit_resize(vct, 64);
        test_bit_capacity_index_state(vct, 1, 64);

        vector_bit_clear(vct);
        test_bit_capacity_index_state(vct, 0, 8);

        vector_bit_free(vct);
    }

    {
        vector_bit *src = vector_bit_new();
        for (uint64_t i = 0; i < 65; ++i) {
            REQUIRE(vector_bit_push(src, 1));
            test_bit_capacity_index_state(src, i + 1, i + 1);
        }

        vector_bit *cpy = vector_bit_dup(src);
        REQUIRE(vector_bit_equal(src, cpy));
        test_bit_capacity_index_state(cpy, 65, 65);

        vector_bit_free(src);
        vector_bit_free(cpy);
    }

    {
        vector_bit *a = vector_bit_make_from_cstr("010");
        vector_bit *b = vector_bit_make_from_cstr("000");

        test_bit_capacity_index_state(a, 3, 3);
        test_bit_capacity_index_state(b, 3, 3);

        vector_bit *z = vector_bit_new();
        REQUIRE(vector_bit_cat(z, a));
        test_bit_capacity_index_state(z, 3, 3);

        REQUIRE(vector_bit_cat(z, b));
        test_bit_capacity_index_state(z, 6, 6);

        vector_bit *expected = vector_bit_make_from_cstr("010000");
        REQUIRE(vector_bit_equal(z, expected));
        vector_bit_free(expected);

        vector_bit_free(a);
        vector_bit_free(b);
        vector_bit_free(z);
    }

    {
        vector_bit *dst = vector_bit_new();
        vector_bit *src = vector_bit_make_from_cstr("01110");

        vector_bit_mov(dst, src);
        test_bit_capacity_index_state(dst, 5, 5);
        REQUIRE(vector_bit_length(src) == 0);

        vector_bit_free(dst);
        vector_bit_free(src);
    }

    {
        vector_bit *a = vector_bit_new();
        vector_bit *b = vector_bit_make_from_cstr("01110");

        size_t cap_a = a->bit_capacity;
        size_t cap_b = b->bit_capacity;
        uint64_t idx_a = a->bit_idx;
        uint64_t idx_b = b->bit_idx;
        void *addr_a = a->v;
        void *addr_b = b->v;

        vector_bit_swap(a, b);

        REQUIRE(a->bit_capacity == cap_b);
        REQUIRE(b->bit_capacity == cap_a);
        REQUIRE(a->v == addr_b);
        REQUIRE(b->v == addr_a);
        REQUIRE(a->bit_idx == idx_b);
        REQUIRE(b->bit_idx == idx_a);

        vector_bit_swap(a, b);

        REQUIRE(a->bit_capacity == cap_a);
        REQUIRE(b->bit_capacity == cap_b);
        REQUIRE(a->v == addr_a);
        REQUIRE(b->v == addr_b);
        REQUIRE(a->bit_idx == idx_a);
        REQUIRE(b->bit_idx == idx_b);

        vector_bit_free(a);
        vector_bit_free(b);
    }

    {
        vector_bit *v = vector_bit_new();

        REQUIRE(vector_bit_push8(v, 0xff));
        test_bit_capacity_index_state(v, 8, 8);
        REQUIRE(*vector_bit_back_byte(v) == 0xff);
        vector_bit_free(v);

        v = vector_bit_new();

        REQUIRE(vector_bit_push16(v, 0xffff));
        test_bit_capacity_index_state(v, 16, 16);
        REQUIRE(*vector_bit_back_byte(v) == 0xff);
        vector_bit_free(v);

        v = vector_bit_new();

        REQUIRE(vector_bit_push32(v, 0xffffffff));
        test_bit_capacity_index_state(v, 32, 32);
        vector_bit_free(v);
    }

    {
        uint8_t buf[4] = { 0xff, 0xff, 0xff, 0xff };
        vector_bit *dst = vector_bit_make_from_mem(buf, 24);

        test_bit_capacity_index_state(dst, 24, 24);

        for (uint64_t i = 0; i < 24; ++i) {
            REQUIRE(vector_bit_access(dst, i) == 1);
        }

        vector_bit_free(dst);
    }
}
