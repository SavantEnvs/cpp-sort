cppsort::ska_sorter on plain `char` ranges of ~200+ elements returns a range that is not sorted
under std::less (signed char / int8_t / uint8_t are fine, so it looks like char is radix-sorted as unsigned
in the large-array path). `ska_char_unsorted.bin`: first byte 46 selects ska on char in an earlier version of
mayhem/fuzz_counting.cpp (which now uses int8_t so the other sorters keep fuzzing).
Standalone repro: vector<char> of 1000 rand() values, cppsort::ska_sort(v), std::is_sorted(v) == false.
