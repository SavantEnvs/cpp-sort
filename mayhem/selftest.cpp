// Known-answer test: each sorter sorts a fixed input and must produce a hard-coded output.
// Prints "PASS <name>" / "FAIL <name>" per case; mayhem/test.sh counts them.
#include <cstdio>
#include <deque>
#include <functional>
#include <string>
#include <vector>
#include <cpp-sort/adapters.h>
#include <cpp-sort/sorters.h>

static const std::vector<int> input = {5, -3, 9, 0, 2, 2, -8, 7, 1, 100, -100, 4, 4, 6, 3};
static const std::vector<int> expected = {-100, -8, -3, 0, 1, 2, 2, 3, 4, 4, 5, 6, 7, 9, 100};

static void report(const char* name, bool ok) { std::printf("%s %s\n", ok ? "PASS" : "FAIL", name); }

template<typename Sorter>
static void check(const char* name, Sorter sorter)
{
    auto v = input;
    sorter(v);
    report(name, v == expected);
}

int main()
{
    check("pdq", cppsort::pdq_sorter{});
    check("merge_insertion", cppsort::merge_insertion_sorter{});
    check("quick", cppsort::quick_sorter{});
    check("merge", cppsort::merge_sorter{});
    check("tim", cppsort::tim_sorter{});
    check("wiki", cppsort::wiki_sorter<>{});
    check("grail", cppsort::grail_sorter<>{});
    check("spin", cppsort::spin_sorter{});
    check("slab", cppsort::slab_sorter{});
    check("smooth", cppsort::smooth_sorter{});
    check("poplar", cppsort::poplar_sorter{});
    check("heap", cppsort::heap_sorter{});
    check("quick_merge", cppsort::quick_merge_sorter{});
    check("mel", cppsort::mel_sorter{});
    check("splay", cppsort::splay_sorter{});
    check("cartesian_tree", cppsort::cartesian_tree_sorter{});
    check("adaptive_shivers", cppsort::adaptive_shivers_sorter{});
    check("insertion", cppsort::insertion_sorter{});
    check("selection", cppsort::selection_sorter{});
    check("spread", cppsort::spread_sorter{});
    check("ska", cppsort::ska_sorter{});
    check("verge", cppsort::verge_adapter<cppsort::pdq_sorter>{});
    check("drop_merge", cppsort::drop_merge_adapter<cppsort::pdq_sorter>{});
    check("split", cppsort::split_adapter<cppsort::pdq_sorter>{});
    check("stable", cppsort::stable_adapter<cppsort::quick_sorter>{});

    {   // descending order with a comparator
        auto v = input;
        cppsort::pdq_sort(v, std::greater<>{});
        report("pdq_greater", v == std::vector<int>(expected.rbegin(), expected.rend()));
    }
    {   // counting sort on small integers
        std::vector<unsigned char> v = {9, 3, 3, 250, 0, 7, 1};
        cppsort::counting_sort(v);
        report("counting", v == std::vector<unsigned char>({0, 1, 3, 3, 7, 9, 250}));
    }
    {   // floats, including negatives and extremes
        std::vector<double> v = {3.5, -0.25, 1e300, -1e300, 0.0, 2.0};
        cppsort::spread_sort(v);
        report("float_spread", v == std::vector<double>({-1e300, -0.25, 0.0, 2.0, 3.5, 1e300}));
    }
    {   // strings
        std::vector<std::string> v = {"pear", "apple", "fig", "", "apples"};
        cppsort::spread_sort(v);
        report("string_spread", v == std::vector<std::string>({"", "apple", "apples", "fig", "pear"}));
    }
    {   // stability through a projection
        std::vector<std::pair<int, char>> v = {{2, 'a'}, {1, 'b'}, {2, 'c'}, {1, 'd'}, {0, 'e'}};
        cppsort::stable_adapter<cppsort::heap_sorter>{}(v, &std::pair<int, char>::first);
        report("stable_projection", v == std::vector<std::pair<int, char>>({{0, 'e'}, {1, 'b'}, {1, 'd'}, {2, 'a'}, {2, 'c'}}));
    }
    {   // deque
        std::deque<int> v(input.begin(), input.end());
        cppsort::merge_insertion_sort(v);
        report("merge_insertion_deque", std::vector<int>(v.begin(), v.end()) == expected);
    }
    return 0;
}
