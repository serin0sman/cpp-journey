#include "exercises.hpp"

#include <catch2/catch_test_macros.hpp>

namespace {
using Strings = std::vector<std::string>;
using Ints = std::vector<int>;
using Counts = std::map<std::string, int>;
}  // namespace

TEST_CASE("exercise 1: join puts separators between parts only", "[ex1]") {
    CHECK(join(Strings{}, ", ") == "");
    CHECK(join(Strings{"solo"}, ", ") == "solo");
    CHECK(join(Strings{"a", "b", "c"}, ", ") == "a, b, c");
    CHECK(join(Strings{"a", "b"}, "") == "ab");
    CHECK(join(Strings{"", "x", ""}, "-") == "-x-");
}

TEST_CASE("exercise 2: first_repeat finds the earliest second occurrence", "[ex2]") {
    CHECK(first_repeat(Ints{}) == std::nullopt);
    CHECK(first_repeat(Ints{1, 2, 3}) == std::nullopt);
    CHECK(first_repeat(Ints{3, 1, 4, 1, 3}) == 1);
    CHECK(first_repeat(Ints{5, 5}) == 5);
    CHECK(first_repeat(Ints{0, -2, 0}) == 0);
}

TEST_CASE("exercise 3: find_score looks up without inserting", "[ex3]") {
    const Counts scores{{"ana", 31}, {"bo", 0}};
    CHECK(find_score(scores, "ana") == 31);
    CHECK(find_score(scores, "bo") == 0);
    CHECK(find_score(scores, "cy") == std::nullopt);

    // The name is a slice of a longer text, so it is not null-terminated.
    const std::string_view line = "ana,bo";
    CHECK(find_score(scores, line.substr(0, 3)) == 31);
    CHECK(find_score(scores, line.substr(0, 2)) == std::nullopt);
    CHECK(scores.size() == 2);
}

TEST_CASE("exercise 4: remove_negatives erases in place", "[ex4]") {
    Ints mixed{1, -2, -3, 4, 0, -5};
    remove_negatives(mixed);
    CHECK(mixed == Ints{1, 4, 0});

    Ints all{-1, -1, -1};
    remove_negatives(all);
    CHECK(all.empty());

    Ints none{2, 7};
    remove_negatives(none);
    CHECK(none == Ints{2, 7});

    Ints nothing;
    remove_negatives(nothing);
    CHECK(nothing.empty());
}

TEST_CASE("exercise 5: first_word returns a view into the input", "[ex5]") {
    const std::string text = "  hello world";
    const std::string_view word = first_word(text);
    CHECK(word == "hello");
    CHECK(word.data() == text.data() + 2);

    CHECK(first_word("one") == "one");
    CHECK(first_word("tail   ") == "tail");
    CHECK(first_word("").empty());
    CHECK(first_word("    ").empty());

    // Must respect the view's length, not look for a terminating '\0'.
    CHECK(first_word(std::string_view("abcdef", 3)) == "abc");
}

TEST_CASE("exercise 6: count_words tallies each word", "[ex6]") {
    CHECK(count_words("the cat and the hat") ==
          Counts{{"and", 1}, {"cat", 1}, {"hat", 1}, {"the", 2}});
    CHECK(count_words("  a  a a  ") == Counts{{"a", 3}});
    CHECK(count_words("Ab ab") == Counts{{"Ab", 1}, {"ab", 1}});
    CHECK(count_words("").empty());
    CHECK(count_words("     ").empty());
}
