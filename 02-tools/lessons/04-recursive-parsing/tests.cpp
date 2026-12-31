#include "exercises.hpp"

#include <catch2/catch_test_macros.hpp>

#include <utility>

namespace {

Node num(long n) { return Node{n}; }
Node sym(const char* name) { return Node{Symbol{name}}; }
Node str(const char* text) { return Node{std::string(text)}; }
template <typename... Nodes>
Node list(Nodes... items) {
    return Node{List{std::move(items)...}};
}

struct Where {
    ReadErrorKind kind;
    std::size_t line;
    std::size_t column;
    bool operator==(const Where&) const = default;
};

Where failure(std::string_view text) {
    try {
        read(text);
    } catch (const ReadError& error) {
        return {error.kind(), error.line(), error.column()};
    }
    FAIL("no ReadError for: " << text);
    return {};
}

std::string nested(std::size_t depth) {
    return std::string(depth, '(') + std::string(depth, ')');
}

}  // namespace

TEST_CASE("exercise 1: describe visits every alternative", "[ex1]") {
    CHECK(describe(Scalar{true}) == "bool:true");
    CHECK(describe(Scalar{false}) == "bool:false");
    CHECK(describe(Scalar{42L}) == "int:42");
    CHECK(describe(Scalar{-0.5}) == "real:-0.5");
    CHECK(describe(Scalar{2.5}) == "real:2.5");
    CHECK(describe(Scalar{"hi"}) == "text:hi");
}

TEST_CASE("exercise 2: to_text prints a whole tree", "[ex2]") {
    CHECK(to_text(num(-7)) == "-7");
    CHECK(to_text(sym("x")) == "x");
    CHECK(to_text(str("say \"hi\"")) == "\"say \"\"hi\"\"\"");
    CHECK(to_text(list()) == "()");
    CHECK(to_text(list(sym("+"), num(1), list(sym("f"), str("")))) == "(+ 1 (f \"\"))");
}

TEST_CASE("exercise 3: read builds atoms and lists", "[ex3]") {
    CHECK(read("42") == num(42));
    CHECK(read("  -7\n") == num(-7));
    CHECK(read("-") == sym("-"));
    CHECK(read("+5") == sym("+5"));
    CHECK(read("12abc") == sym("12abc"));
    CHECK(read("()") == list());
    CHECK(read("(a(b)c)") == list(sym("a"), list(sym("b")), sym("c")));
    CHECK(read("(+ 1\n\t(* 2 3) )") ==
          list(sym("+"), num(1), list(sym("*"), num(2), num(3))));
}

TEST_CASE("exercise 4: read handles text and comments", "[ex4]") {
    CHECK(read("\"a b (c);\"") == str("a b (c);"));
    CHECK(read("\"\"") == str(""));
    CHECK(read("\"say \"\"hi\"\"\"") == str("say \"hi\""));
    CHECK(read("\"two\nlines\"") == str("two\nlines"));
    CHECK(read("; heading\n(a ; why\n b) ; end") == list(sym("a"), sym("b")));
    CHECK(read("(x\"y\")") == list(sym("x"), str("y")));
}

TEST_CASE("exercise 5: read errors carry kind, line and column", "[ex5]") {
    using K = ReadErrorKind;
    CHECK(failure("") == Where{K::unexpected_end, 1, 1});
    CHECK(failure("(a\n  (b") == Where{K::unexpected_end, 2, 5});
    CHECK(failure("\"open") == Where{K::unexpected_end, 1, 6});
    CHECK(failure("  )") == Where{K::unexpected_close, 1, 3});
    CHECK(failure("(a)\n)") == Where{K::trailing_input, 2, 1});
    CHECK(failure("1 2") == Where{K::trailing_input, 1, 3});
    CHECK(failure("\"a\nb\" x") == Where{K::trailing_input, 2, 4});
    CHECK(failure("(f\n 99999999999999999999)") == Where{K::number_out_of_range, 2, 2});
}

TEST_CASE("exercise 5: nesting has a limit", "[ex5]") {
    CHECK_NOTHROW(read(nested(kMaxDepth)));
    CHECK(failure(nested(kMaxDepth + 1)) == Where{ReadErrorKind::too_deep, 1, kMaxDepth + 1});
    CHECK(failure(std::string(200'000, '(')) ==
          Where{ReadErrorKind::too_deep, 1, kMaxDepth + 1});
}

TEST_CASE("exercise 6: evaluate looks operators up by name", "[ex6]") {
    long calls = 0;
    Operators ops;
    ops["sum"] = [](const std::vector<long>& v) {
        long total = 0;
        for (const long x : v) {
            total += x;
        }
        return total;
    };
    ops["count"] = [&calls](const std::vector<long>& v) {
        ++calls;
        return static_cast<long>(v.size());
    };

    CHECK(evaluate(num(5), ops) == 5);
    CHECK(evaluate(list(sym("sum")), ops) == 0);
    CHECK(evaluate(list(sym("sum"), num(1), list(sym("count"), num(9), num(9)), num(4)), ops) ==
          7);
    CHECK(calls == 1);

    CHECK_THROWS_AS(evaluate(sym("sum"), ops), EvalError);
    CHECK_THROWS_AS(evaluate(str("1"), ops), EvalError);
    CHECK_THROWS_AS(evaluate(list(), ops), EvalError);
    CHECK_THROWS_AS(evaluate(list(num(1), num(2)), ops), EvalError);
    CHECK_THROWS_AS(evaluate(list(sym("nope")), ops), EvalError);
}
