// counting_sorter and the radix-style sorters on small and unsigned integers, forward and reversed.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>
#include <cpp-sort/sorters/counting_sorter.h>
#include <cpp-sort/sorters/ska_sorter.h>
#include <cpp-sort/sorters/spread_sorter.h>
#include "common.h"

template<typename T, typename Sorter>
static void run(const uint8_t* data, size_t size, Sorter sorter, bool reversed)
{
    auto orig = decode<T>(data, size);
    auto v = orig;
    if (reversed) {
        // Sorting the reversed view ascending leaves the range in descending order.
        sorter(v.rbegin(), v.rend());
        check_sorted_permutation(v, orig, std::greater<>{});
    } else {
        sorter(v.begin(), v.end());
        check_sorted_permutation(v, orig, std::less<>{});
    }
}

template<typename T>
static void run_counting(const uint8_t* data, size_t size, int which, bool reversed)
{
    switch (which) {
        case 0: run<T>(data, size, cppsort::counting_sorter{}, reversed); break;
        case 1: run<T>(data, size, cppsort::spread_sorter{}, reversed); break;
        case 2: run<T>(data, size, cppsort::integer_spread_sorter{}, reversed); break;
        default: run<T>(data, size, cppsort::ska_sorter{}, reversed); break;
    }
}

template<typename T>
static void run_radix(const uint8_t* data, size_t size, int which, bool reversed)
{
    switch (which % 3) {
        case 0: run<T>(data, size, cppsort::spread_sorter{}, reversed); break;
        case 1: run<T>(data, size, cppsort::integer_spread_sorter{}, reversed); break;
        default: run<T>(data, size, cppsort::ska_sorter{}, reversed); break;
    }
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 1) return -1;
    uint8_t mode = data[0];
    ++data; --size;
    bool reversed = mode & 1;
    int which = (mode >> 4) & 3;
    switch ((mode >> 1) & 7) {
        case 0: run_counting<uint8_t>(data, size, which, reversed); break;
        case 1: run_counting<int8_t>(data, size, which, reversed); break;
        case 2: run_counting<int16_t>(data, size, which, reversed); break;
        case 3: run_counting<uint16_t>(data, size, which, reversed); break;
        case 4: run_radix<uint32_t>(data, size, which, reversed); break;
        case 5: run_radix<uint64_t>(data, size, which, reversed); break;
        case 6: run_radix<int32_t>(data, size, which, reversed); break;
        default: run_radix<int8_t>(data, size, which, reversed); break;
    }
    return 0;
}
