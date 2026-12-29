// spread_sorter family and ska_sorter on floats, integers and strings.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include <cpp-sort/sorters/ska_sorter.h>
#include <cpp-sort/sorters/spread_sorter.h>
#include "common.h"

template<typename T, typename Sorter>
static void run(const uint8_t* data, size_t size, Sorter sorter)
{
    auto orig = decode<T>(data, size);
    auto v = orig;
    sorter(v);
    check_sorted_permutation(v, orig, std::less<>{});
}

template<typename T>
static void run_floating(const uint8_t* data, size_t size, int which)
{
    // Precondition: NaN has no place in a strict weak ordering (the sorters' documented
    // requirement for float_sorter / std::less), so such inputs are rejected.
    for (const T& x : decode<T>(data, size))
        if (std::isnan(x)) return;
    switch (which) {
        case 0: run<T>(data, size, cppsort::spread_sorter{}); break;
        case 1: run<T>(data, size, cppsort::float_spread_sorter{}); break;
        default: run<T>(data, size, cppsort::ska_sorter{}); break;
    }
}

template<typename T>
static void run_integer(const uint8_t* data, size_t size, int which)
{
    switch (which) {
        case 0: run<T>(data, size, cppsort::spread_sorter{}); break;
        case 1: run<T>(data, size, cppsort::integer_spread_sorter{}); break;
        default: run<T>(data, size, cppsort::ska_sorter{}); break;
    }
}

static void run_strings(const uint8_t* data, size_t size, int which)
{
    // Split on 0xff bytes into strings (a byte separator, not a repair of the input).
    std::vector<std::string> orig;
    std::string cur;
    for (size_t i = 0; i < size; ++i) {
        if (data[i] == 0xff) { orig.push_back(cur); cur.clear(); }
        else cur.push_back(char(data[i]));
    }
    orig.push_back(cur);
    auto v = orig;
    switch (which) {
        case 0: cppsort::spread_sort(v); break;
        case 1: cppsort::string_spread_sort(v); break;
        default: cppsort::ska_sort(v); break;
    }
    check_sorted_permutation(v, orig, std::less<>{});
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 1) return -1;
    uint8_t mode = data[0];
    ++data; --size;
    int which = (mode >> 4) % 3;
    switch (mode & 7) {
        case 0: run_floating<float>(data, size, which); break;
        case 1: run_floating<double>(data, size, which); break;
        case 2: run_integer<int64_t>(data, size, which); break;
        case 3: run_integer<int32_t>(data, size, which); break;
        case 4: run_integer<int16_t>(data, size, which); break;
        case 5: run_integer<uint64_t>(data, size, which); break;
        default: run_strings(data, size, which); break;
    }
    return 0;
}
