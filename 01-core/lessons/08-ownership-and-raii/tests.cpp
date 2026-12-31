#include "exercises.hpp"

#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

using Log = std::vector<std::string>;

namespace {

// A template, so that the branch is skipped when moving does not compile.
template <class Stack>
void check_move(Stack& stack) {
    REQUIRE(std::is_move_constructible_v<Stack>);
    if constexpr (std::is_move_constructible_v<Stack>) {
        Stack taken = std::move(stack);
        CHECK(taken.size() == 1000);
        CHECK(taken.pop() == std::optional<int>{999});
    }
}

}  // namespace

TEST_CASE("Tracer logs its birth and its death", "[ex1]") {
    Log log;
    {
        Tracer outer(log, "outer");
        CHECK(log == Log{"+outer"});
        {
            Tracer inner(log, "inner");
            CHECK(log == Log{"+outer", "+inner"});
        }
        CHECK(log == Log{"+outer", "+inner", "-inner"});
    }
    CHECK(log == Log{"+outer", "+inner", "-inner", "-outer"});
}

TEST_CASE("Tracers die in reverse order, also when an exception passes", "[ex1]") {
    Log log;
    try {
        Tracer a(log, "a");
        Tracer b(log, "b");
        throw std::runtime_error("boom");
    } catch (const std::runtime_error&) {
        log.push_back("caught");
    }
    CHECK(log == Log{"+a", "+b", "-b", "-a", "caught"});
}

TEST_CASE("Ticket gives its number back at the end of the scope", "[ex2]") {
    TicketMachine machine;
    {
        const Ticket first(machine);
        const Ticket second(machine);
        CHECK(machine.outstanding() == 2);
        CHECK(first.number() != second.number());
    }
    CHECK(machine.outstanding() == 0);
    CHECK(machine.bad_returns() == 0);
}

TEST_CASE("Ticket gives its number back when an exception passes", "[ex2]") {
    TicketMachine machine;
    try {
        const Ticket ticket(machine);
        CHECK(machine.outstanding() == 1);
        throw std::out_of_range("boom");
    } catch (const std::out_of_range&) {
    }
    CHECK(machine.outstanding() == 0);
    CHECK(machine.bad_returns() == 0);
}

TEST_CASE("Ticket cannot be copied", "[ex2]") {
    TicketMachine machine;
    const Ticket ticket(machine);
    CHECK(machine.outstanding() == 1);
    CHECK_FALSE(std::is_copy_constructible_v<Ticket>);
    CHECK_FALSE(std::is_copy_assignable_v<Ticket>);
}

TEST_CASE("LinkedStack is last in, first out", "[ex3]") {
    LinkedStack stack;
    CHECK(stack.size() == 0);
    CHECK(stack.pop() == std::nullopt);
    stack.push(1);
    stack.push(2);
    stack.push(3);
    CHECK(stack.size() == 3);
    CHECK(stack.pop() == std::optional<int>{3});
    CHECK(stack.pop() == std::optional<int>{2});
    stack.push(4);
    CHECK(stack.pop() == std::optional<int>{4});
    CHECK(stack.pop() == std::optional<int>{1});
    CHECK(stack.pop() == std::nullopt);
    CHECK(stack.size() == 0);
}

TEST_CASE("LinkedStack can be moved but not copied", "[ex3]") {
    LinkedStack stack;
    for (int i = 0; i < 1000; ++i) {
        stack.push(i);
    }
    CHECK_FALSE(std::is_copy_constructible_v<LinkedStack>);
    CHECK_FALSE(std::is_copy_assignable_v<LinkedStack>);
    check_move(stack);
}

TEST_CASE("a team shares one score", "[ex4]") {
    std::vector<Player> team = make_team(3);
    REQUIRE(team.size() == 3);
    REQUIRE(team[0].score != nullptr);
    CHECK(*team[0].score == 0);
    CHECK(team[0].score == team[1].score);
    CHECK(team[0].score == team[2].score);
    CHECK(team[0].score.use_count() == 3);
    *team[2].score += 5;
    CHECK(*team[0].score == 5);
}

TEST_CASE("the score is freed with the last player", "[ex4]") {
    std::vector<Player> team = make_team(2);
    REQUIRE(team.size() == 2);
    const std::weak_ptr<int> watcher = team[0].score;  // looks without owning
    CHECK_FALSE(watcher.expired());
    team.pop_back();
    CHECK_FALSE(watcher.expired());
    team.clear();
    CHECK(watcher.expired());
    CHECK(make_team(0).empty());
    CHECK(make_team(1).front().score != make_team(1).front().score);
}
