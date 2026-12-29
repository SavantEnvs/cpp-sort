// The remaining comparison sorters, on pairs sorted through a projection; stability is checked
// for every sorter that declares itself always stable.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>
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
    // permutation: every (key, position) pair is present exactly once
    auto a = v, b = orig;
    std::sort(a.begin(), a.end());
    std::sort(b.begin(), b.end());
    CHECK(a == b);
    if constexpr (cppsort::is_always_stable_v<Sorter>) {
        for (size_t i = 1; i < v.size(); ++i)
            if (v[i - 1].first == v[i].first) CHECK(v[i - 1].second < v[i].second);
    }
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 2) return -1;
    uint8_t which = data[0], flags = data[1];
    data += 2; size -= 2;
    bool greater = flags & 1;
    switch (which % 19) {
        case 0: run<cppsort::quick_sorter>(data, size, greater); break;
        case 1: run<cppsort::merge_sorter>(data, size, greater); break;
        case 2: run<cppsort::tim_sorter>(data, size, greater); break;
        case 3: run<cppsort::wiki_sorter<>>(data, size, greater); break;
        case 4: run<cppsort::grail_sorter<>>(data, size, greater); break;
        case 5: run<cppsort::spin_sorter>(data, size, greater); break;
        case 6: run<cppsort::slab_sorter>(data, size, greater); break;
        case 7: run<cppsort::smooth_sorter>(data, size, greater); break;
        case 8: run<cppsort::poplar_sorter>(data, size, greater); break;
        case 9: run<cppsort::heap_sorter>(data, size, greater); break;
        case 10: run<cppsort::d_ary_heap_sorter<3>>(data, size, greater); break;
        case 11: run<cppsort::quick_merge_sorter>(data, size, greater); break;
        case 12: run<cppsort::mel_sorter>(data, size, greater); break;
        case 13: run<cppsort::splay_sorter>(data, size, greater); break;
        case 14: run<cppsort::cartesian_tree_sorter>(data, size, greater); break;
        case 15: run<cppsort::adaptive_shivers_sorter>(data, size, greater); break;
        case 16: run<cppsort::insertion_sorter>(data, size, greater); break;
        case 17: run<cppsort::selection_sorter>(data, size, greater); break;
        default: run<cppsort::std_sorter>(data, size, greater); break;
    }
    return 0;
}
