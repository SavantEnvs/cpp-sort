// Sorter adapters wrapping other sorters, on pairs sorted through a projection.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <list>
#include <utility>
#include <vector>
#include <cpp-sort/adapters.h>
#include <cpp-sort/sorters.h>
#include <cpp-sort/sorter_traits.h>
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
    auto less_key = [](const Item& a, const Item& b) { return a.first < b.first; };
    auto greater_key = [](const Item& a, const Item& b) { return a.first > b.first; };
    CHECK(v.size() == orig.size());
    if (greater) CHECK(std::is_sorted(v.begin(), v.end(), greater_key));
    else CHECK(std::is_sorted(v.begin(), v.end(), less_key));
    auto a = v, b = orig;
    std::sort(a.begin(), a.end());
    std::sort(b.begin(), b.end());
    CHECK(a == b);
    if constexpr (cppsort::is_always_stable_v<Sorter>) {
        for (size_t i = 1; i < v.size(); ++i)
            if (v[i - 1].first == v[i].first) CHECK(v[i - 1].second < v[i].second);
    }
}

// std::list goes through the container-aware / bidirectional paths.
static void run_list(const uint8_t* data, size_t size)
{
    auto orig = decode<uint16_t>(data, size);
    std::list<uint16_t> l(orig.begin(), orig.end());
    cppsort::self_sort_adapter<cppsort::quick_sorter>{}(l);
    check_sorted_permutation(std::vector<uint16_t>(l.begin(), l.end()), orig, std::less<>{});
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 2) return -1;
    uint8_t which = data[0], flags = data[1];
    data += 2; size -= 2;
    bool greater = flags & 1;
    switch (which % 12) {
        case 0: run<cppsort::stable_adapter<cppsort::quick_sorter>>(data, size, greater); break;
        case 1: run<cppsort::stable_adapter<cppsort::heap_sorter>>(data, size, greater); break;
        case 2: run<cppsort::hybrid_adapter<cppsort::insertion_sorter, cppsort::pdq_sorter>>(data, size, greater); break;
        case 3: run<cppsort::self_sort_adapter<cppsort::heap_sorter>>(data, size, greater); break;
        case 4: run<cppsort::schwartz_adapter<cppsort::pdq_sorter>>(data, size, greater); break;
        case 5: run<cppsort::drop_merge_adapter<cppsort::pdq_sorter>>(data, size, greater); break;
        case 6: run<cppsort::split_adapter<cppsort::pdq_sorter>>(data, size, greater); break;
        case 7: run<cppsort::indirect_adapter<cppsort::pdq_sorter>>(data, size, greater); break;
        case 8: run<cppsort::out_of_place_adapter<cppsort::pdq_sorter>>(data, size, greater); break;
        case 9: run<cppsort::stable_adapter<cppsort::drop_merge_adapter<cppsort::pdq_sorter>>>(data, size, greater); break;
        case 10: run<cppsort::stable_adapter<cppsort::split_adapter<cppsort::pdq_sorter>>>(data, size, greater); break;
        default: run_list(data, size); break;
    }
    return 0;
}
