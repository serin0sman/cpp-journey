#include "exercises.hpp"
#include "probe.hpp"

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size);

using Bytes = std::vector<std::uint8_t>;

TEST_CASE("exercise 1: sum_last stays inside the array", "[ex1]") {
    const std::vector<int> values{1, 2, 3, 4};
    CHECK(sum_last(values.data(), values.size(), 2) == 7);
    CHECK(sum_last(values.data(), values.size(), 4) == 10);
    CHECK(sum_last(values.data(), values.size(), 0) == 0);
    CHECK(sum_last(values.data(), values.size(), 10) == 10);
    const std::vector<int> one{5};
    CHECK(sum_last(one.data(), one.size(), 1) == 5);
}

TEST_CASE("exercise 2a: file_suffix returns a view that stays valid", "[ex2]") {
    const std::string path = "/a/rather/long/directory/name/report.markdown";
    const std::string_view suffix = file_suffix(path);
    CHECK(suffix == "markdown");
    // It must point into `path` itself, not into a copy.
    CHECK(suffix.data() == path.data() + path.size() - suffix.size());
    const std::string bare = "a-name-without-any-dot-in-it";
    CHECK(file_suffix(bare).empty());
}

TEST_CASE("exercise 2b: duplicate_first survives the vector growing", "[ex2]") {
    std::vector<std::string> names{"the first name, long enough to be on the heap", "second"};
    const std::string original = names[0];
    CHECK(duplicate_first(names, " (copy)") == original);
    REQUIRE(names.size() == 3);
    CHECK(names[0] == original);
    CHECK(names[2] == original + " (copy)");
}

TEST_CASE("exercise 3: SampleLog frees its memory and copies deeply", "[ex3]") {
    SampleLog log(3);
    CHECK(log.add(1));

    SampleLog snapshot = log;
    CHECK(log.add(2));
    CHECK(snapshot.add(3));
    CHECK(log.at(1) == 2);
    CHECK(snapshot.at(1) == 3);
    CHECK(snapshot.at(0) == 1);

    SampleLog other(1);
    other = log;
    CHECK(other.size() == 2);
    CHECK(other.add(9));
    CHECK_FALSE(other.add(10));
    CHECK(log.size() == 2);
    CHECK_THROWS_AS(log.at(2), std::out_of_range);
}

TEST_CASE("exercise 4: total_bytes does not overflow", "[ex4]") {
    CHECK(total_bytes(1000, 1000) == 1'000'000);
    CHECK(total_bytes(0, 512) == 0);
    CHECK(total_bytes(100'000, 100'000) == 10'000'000'000LL);
    CHECK(total_bytes(2'000'000'000, 4) == 8'000'000'000LL);
}

TEST_CASE("exercise 5: the fuzz target passes its input to the decoder", "[ex5]") {
    const Bytes first{1, 'x', 'x'};
    const Bytes second{2, 'h', 'i', static_cast<std::uint8_t>('h' + 'i')};
    const std::size_t before = probe_calls;

    CHECK(LLVMFuzzerTestOneInput(first.data(), first.size()) == 0);
    CHECK(probe_last_input == first);
    CHECK(LLVMFuzzerTestOneInput(second.data(), second.size()) == 0);
    CHECK(probe_last_input == second);
    CHECK(probe_calls == before + 2);
}

TEST_CASE("exercise 6: decode_frame is safe on damaged input", "[ex6]") {
    // Each vector is exactly as large as its contents, so one byte too far is caught.
    CHECK_FALSE(decode_frame(Bytes{}).has_value());
    CHECK_FALSE(decode_frame(Bytes{3}).has_value());
    CHECK_FALSE(decode_frame(Bytes{200, 'a', 'b'}).has_value());
    CHECK_FALSE(decode_frame(Bytes{3, 'a', 'b', 'c'}).has_value());
    CHECK_FALSE(decode_frame(Bytes{3, 'a', 'b', 'c', 38, 0}).has_value());  // extra byte
    CHECK_FALSE(decode_frame(Bytes{3, 'a', 'b', 'c', 39}).has_value());     // bad checksum

    CHECK(decode_frame(Bytes{3, 'a', 'b', 'c', 38}) == "abc");  // (97+98+99) % 256
    CHECK(decode_frame(Bytes{0, 0}) == "");
}
