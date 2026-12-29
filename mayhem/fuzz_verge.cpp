// verge_adapter wrapping other sorters, ascending and descending, through a projection.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>
#include <cpp-sort/adapters/verge_adapter.h>
#include <cpp-sort/sorters/heap_sorter.h>
#include <cpp-sort/sorters/pdq_sorter.h>
#include <cpp-sort/sorters/quick_sorter.h>
#include "common.h"

using Item = std::pair<uint16_t, uint16_t>;   // (key, original position)

template<typename Sorter>
static void run(const uint8_t* data, size_t size, bool greater)
{
    auto keys = decode<uint16_t>(data, size);
    std::vector<Item> orig;
    for (size_t i = 0; i < keys.size(); ++i) orig.emplace_back(keys[i], uint16_t(i));
    auto v = orig;
    if (greater) Sorter{}(v, std::greater<>{}, &Item::first);
    else Sorter{}(v, &Item::first);
    CHECK(v.size() == orig.size());
    if (greater) CHECK(std::is_sorted(v.begin(), v.end(), [](const Item& a, const Item& b) { return a.first > b.first; }));
    else CHECK(std::is_sorted(v.begin(), v.end(), [](const Item& a, const Item& b) { return a.first < b.first; }));
    auto a = v, b = orig;
    std::sort(a.begin(), a.end());
    std::sort(b.begin(), b.end());
    CHECK(a == b);
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 2) return -1;
    uint8_t which = data[0], flags = data[1];
    data += 2; size -= 2;
    bool greater = flags & 1;
    switch (which % 3) {
        case 0: run<cppsort::verge_adapter<cppsort::pdq_sorter>>(data, size, greater); break;
        case 1: run<cppsort::verge_adapter<cppsort::quick_sorter>>(data, size, greater); break;
        default: run<cppsort::verge_adapter<cppsort::heap_sorter>>(data, size, greater); break;
    }
    return 0;
}
