// Shared helpers for the cpp-sort fuzz harnesses: decode the fuzzer bytes into a sequence.
#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

// Reads `data` as consecutive values of T (a trailing partial value is ignored).
template<typename T>
std::vector<T> decode(const uint8_t* data, size_t size)
{
    std::vector<T> out(size / sizeof(T));
    if (!out.empty()) std::memcpy(out.data(), data, out.size() * sizeof(T));
    return out;
}

// A violated postcondition is a library bug: abort() so it is reported as a crash.
#define CHECK(cond) do { if (!(cond)) std::abort(); } while (0)

// Sorted by `cmp` and a permutation of `orig` (compared against std::sort of a copy).
template<typename V, typename Cmp>
void check_sorted_permutation(const V& result, V orig, Cmp cmp)
{
    CHECK(result.size() == orig.size());
    CHECK(std::is_sorted(result.begin(), result.end(), cmp));
    std::sort(orig.begin(), orig.end(), cmp);
    CHECK(std::equal(result.begin(), result.end(), orig.begin(),
                     [&](const auto& a, const auto& b) { return !cmp(a, b) && !cmp(b, a); }));
}
