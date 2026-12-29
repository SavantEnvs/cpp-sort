verge_adapter<pdq_sorter> (also quick/heap) called as `sorter(range, std::greater<>{})` can return a
range that is NOT sorted descending. `verge_greater_unsorted.bin` (first byte 3 -> pdq, flag byte 3 ->
greater, then 128 uint16 keys; see mayhem/fuzz_verge.cpp, which checks `is_sorted` and aborts) shows it:
the result ends `... 65337 826 771 771 ... 65283 60575 52240 20993 14853 771 771 771 771 771`.
Ascending order (`std::less`) is fine. Found with `fuzz_adapters` before verge was split out.
Not a harness issue: plain `std::vector<uint16_t>` with no projection reproduces it.
