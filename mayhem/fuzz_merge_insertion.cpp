// merge_insertion_sorter on random-access ranges (vector, deque); the sorter statically requires
// random-access iterators in this version, so std::list is not a valid input type.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <deque>
#include <vector>
#include <cpp-sort/sorters/merge_insertion_sorter.h>
#include "common.h"

template<typename T, typename Cmp>
static void run(const uint8_t* data, size_t size, bool as_deque, Cmp cmp)
{
    auto orig = decode<T>(data, size);
    if (as_deque) {
        std::deque<T> l(orig.begin(), orig.end());
        cppsort::merge_insertion_sort(l, cmp);
        std::vector<T> res(l.begin(), l.end());
        check_sorted_permutation(res, orig, cmp);
    } else {
        auto v = orig;
        cppsort::merge_insertion_sorter{}(v, cmp);
        check_sorted_permutation(v, orig, cmp);
    }
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 1) return -1;
    uint8_t mode = data[0];
    ++data; --size;
    bool as_deque = mode & 1;
    bool greater = mode & 2;
    switch ((mode >> 2) % 3) {
        case 0:
            if (greater) run<int8_t>(data, size, as_deque, std::greater<>{});
            else run<int8_t>(data, size, as_deque, std::less<>{});
            break;
        case 1:
            if (greater) run<int16_t>(data, size, as_deque, std::greater<>{});
            else run<int16_t>(data, size, as_deque, std::less<>{});
            break;
        default:
            if (greater) run<int32_t>(data, size, as_deque, std::greater<>{});
            else run<int32_t>(data, size, as_deque, std::less<>{});
            break;
    }
    return 0;
}
