#include "exercises.hpp"
#include "test_support.hpp"

#include <atomic>
#include <thread>
#include <vector>

#include <catch2/catch_test_macros.hpp>

// Catch2 assertions are not thread-safe: threads only record, the test thread checks.

TEST_CASE("Scoreboard adds up points per player") {
    Scoreboard board;
    CHECK(board.total("ada") == 0);
    CHECK(board.players() == 0);  // asking about someone does not add them
    board.add("ada", 5);
    board.add("bob", 2);
    board.add("ada", -1);
    const Scoreboard& view = board;
    CHECK(view.total("ada") == 4);
    CHECK(view.total("bob") == 2);
    CHECK(view.players() == 2);
}

TEST_CASE("Scoreboard loses nothing under concurrent use") {
    Scoreboard board;
    board.add("p0", 0);
    std::atomic<int> errors{0};
    {
        std::vector<std::jthread> threads;
        for (int t = 0; t < 8; ++t) {
            threads.emplace_back([&] {
                try {
                    for (int i = 0; i < 1000; ++i) {
                        const std::string name = "p" + std::to_string(i % 4);
                        board.add(name, 1);
                        if (board.total(name) <= 0 || board.players() > 4) ++errors;
                    }
                } catch (...) {
                    ++errors;
                }
            });
        }
    }
    CHECK(errors.load() == 0);
    for (int p = 0; p < 4; ++p) CHECK(board.total("p" + std::to_string(p)) == 2000);
    CHECK(board.players() == 4);
}

TEST_CASE("transfer moves money only when there is enough") {
    Account a;
    Account b;
    a.balance = 100;
    CHECK(transfer(a, b, 30));
    CHECK(a.balance == 70);
    CHECK(b.balance == 30);
    CHECK_FALSE(transfer(a, b, 71));
    CHECK(a.balance == 70);
    CHECK(transfer(a, b, 70));
    CHECK(a.balance == 0);
    CHECK(combined_balance(a, b) == 100);
}

TEST_CASE("transfer to the same account changes nothing and does not deadlock") {
    Account a;
    a.balance = 50;
    CHECK(transfer(a, a, 20));
    CHECK(a.balance == 50);
    CHECK_FALSE(transfer(a, a, 51));
    CHECK(a.balance == 50);
}

TEST_CASE("transfers in both directions never deadlock or lose money") {
    Account a;
    Account b;
    a.balance = 10'000;
    b.balance = 10'000;
    REQUIRE(combined_balance(a, b) == 20'000);

    std::atomic<int> errors{0};
    {
        std::vector<std::jthread> threads;
        for (int t = 0; t < 6; ++t) {
            threads.emplace_back([&, t] {
                try {
                    for (int i = 0; i < 2000; ++i) {
                        if (t % 2 == 0) {
                            transfer(a, b, 3);
                        } else {
                            transfer(b, a, 2);
                        }
                        if (combined_balance(t % 2 == 0 ? b : a, t % 2 == 0 ? a : b) != 20'000) {
                            ++errors;
                        }
                    }
                } catch (...) {
                    ++errors;
                }
            });
        }
    }
    CHECK(errors.load() == 0);
    CHECK(a.balance + b.balance == 20'000);
}

TEST_CASE("Gate that is already open does not block") {
    Gate gate;
    CHECK_FALSE(gate.is_open());
    gate.open();
    gate.open();
    CHECK(gate.is_open());
    gate.wait();  // the notification happened long ago
    CHECK(gate.waiting() == 0);
}

namespace {
// Releases blocked threads even if a check above them fails or throws.
struct OpenOnExit {
    Gate& gate;
    ~OpenOnExit() {
        try {
            gate.open();
        } catch (...) {
        }
    }
};
struct CloseOnExit {
    Budget& budget;
    ~CloseOnExit() {
        try {
            budget.close();
        } catch (...) {
        }
    }
};
}  // namespace

TEST_CASE("Gate holds every waiter until it is opened") {
    Gate gate;
    REQUIRE_FALSE(gate.is_open());
    std::atomic<int> returned{0};
    std::vector<std::jthread> waiters;
    const OpenOnExit guard{gate};
    for (int i = 0; i < 3; ++i) {
        waiters.emplace_back([&] {
            try {
                gate.wait();
                ++returned;
            } catch (...) {
            }
        });
    }
    const bool all_blocked = eventually([&] { return gate.waiting() == 3; });
    const int early = returned.load();
    gate.open();
    waiters.clear();  // join
    CHECK(all_blocked);
    CHECK(early == 0);
    CHECK(returned.load() == 3);
    CHECK(gate.waiting() == 0);
}

TEST_CASE("Budget hands out and takes back units") {
    Budget budget(10);
    CHECK(budget.available() == 10);
    CHECK(budget.acquire(4));
    CHECK(budget.try_acquire(6));
    CHECK_FALSE(budget.try_acquire(1));
    CHECK(budget.available() == 0);
    budget.release(7);
    CHECK(budget.available() == 7);
    CHECK_THROWS_AS(budget.acquire(11), std::invalid_argument);
    CHECK(budget.available() == 7);
    CHECK(budget.waiting() == 0);
}

TEST_CASE("Budget acquire blocks until enough is released") {
    Budget budget(3);
    REQUIRE(budget.acquire(3));
    std::atomic<int> result{-1};
    std::vector<std::jthread> waiters;
    const CloseOnExit guard{budget};
    waiters.emplace_back([&] {
        try {
            result = budget.acquire(2) ? 1 : 0;
        } catch (...) {
        }
    });
    const bool blocked = eventually([&] { return budget.waiting() == 1; });
    budget.release(1);  // not yet enough
    const bool still_blocked = result.load() == -1;
    budget.release(1);
    const bool woke = eventually([&] { return result.load() != -1; });
    budget.close();
    waiters.clear();
    CHECK(blocked);
    CHECK(still_blocked);
    CHECK(woke);
    CHECK(result.load() == 1);
    CHECK(budget.available() == 0);
}

TEST_CASE("Budget release reaches a small request queued beside a large one") {
    // Repeated because which sleeper a single notification picks is not specified.
    for (int round = 0; round < 20; ++round) {
        Budget budget(4);
        REQUIRE(budget.acquire(4));
        std::atomic<int> large{-1};
        std::atomic<int> small{-1};
        std::vector<std::jthread> waiters;
        const CloseOnExit guard{budget};
        waiters.emplace_back([&] {
            try {
                large = budget.acquire(3) ? 1 : 0;
            } catch (...) {
            }
        });
        REQUIRE(eventually([&] { return budget.waiting() == 1; }));
        waiters.emplace_back([&] {
            try {
                small = budget.acquire(1) ? 1 : 0;
            } catch (...) {
            }
        });
        const bool both_blocked = eventually([&] { return budget.waiting() == 2; });
        budget.release(1);
        const bool small_served = eventually([&] { return small.load() != -1; });
        budget.close();
        waiters.clear();
        REQUIRE(both_blocked);
        REQUIRE(small_served);
        REQUIRE(small.load() == 1);
        REQUIRE(large.load() == 0);
    }
}

TEST_CASE("Budget close wakes every waiter and refuses later requests") {
    Budget budget(2);
    REQUIRE(budget.acquire(2));
    std::atomic<int> refused{0};
    std::vector<std::jthread> waiters;
    const CloseOnExit guard{budget};
    for (int i = 0; i < 3; ++i) {
        waiters.emplace_back([&] {
            try {
                if (!budget.acquire(1)) ++refused;
            } catch (...) {
            }
        });
    }
    const bool all_blocked = eventually([&] { return budget.waiting() == 3; });
    budget.close();
    budget.close();
    waiters.clear();
    CHECK(all_blocked);
    CHECK(refused.load() == 3);
    CHECK(budget.waiting() == 0);
    budget.release(2);
    CHECK(budget.available() == 2);
    CHECK_FALSE(budget.acquire(1));
    CHECK_FALSE(budget.try_acquire(1));
    CHECK(budget.available() == 2);
}
