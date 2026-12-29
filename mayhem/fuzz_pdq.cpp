// pdq_sorter (including its branchless partition for arithmetic types) on integers.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>
#include <cpp-sort/sorters/pdq_sorter.h>
#include "common.h"

template<typename T, typename Cmp>
static void run(const uint8_t* data, size_t size, Cmp cmp)
{
    auto orig = decode<T>(data, size);
    auto v = orig;
    cppsort::pdq_sort(v, cmp);
    check_sorted_permutation(v, orig, cmp);
}

template<typename T>
static void run_both(const uint8_t* data, size_t size, bool greater)
{
    if (greater) run<T>(data, size, std::greater<>{});
    else run<T>(data, size, std::less<>{});
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 1) return -1;
    uint8_t mode = data[0];
    ++data; --size;
    bool greater = mode & 1;
    switch ((mode >> 1) % 6) {
        case 0: run_both<int8_t>(data, size, greater); break;
        case 1: run_both<uint8_t>(data, size, greater); break;
        case 2: run_both<int16_t>(data, size, greater); break;
        case 3: run_both<int32_t>(data, size, greater); break;
        case 4: run_both<int64_t>(data, size, greater); break;
        default: run_both<uint64_t>(data, size, greater); break;
    }
    return 0;
}
