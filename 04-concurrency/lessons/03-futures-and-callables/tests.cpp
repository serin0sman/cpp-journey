#include "exercises.hpp"
#include "test_support.hpp"

#include <atomic>
#include <memory>

#include <catch2/catch_test_macros.hpp>

TEST_CASE("CommandTable runs commands by name") {
    CommandTable table;
    CHECK(table.size() == 0);
    CHECK_FALSE(table.run("add", 1, 2).has_value());
    int calls = 0;
    table.add("add", [](int a, int b) { return a + b; });
    table.add("count", [&calls](int, int) { return ++calls; });
    CHECK(table.size() == 2);
    CHECK(table.run("add", 2, 3) == 5);
    CHECK(table.run("count", 0, 0) == 1);
    CHECK(table.run("count", 0, 0) == 2);
    table.add("add", [](int a, int b) { return a * b; });
    CHECK(table.size() == 2);
    CHECK(table.run("add", 2, 3) == 6);
    CHECK_FALSE(table.run("ad", 2, 3).has_value());
}

TEST_CASE("fulfil_largest delivers the largest value, also from another thread") {
    std::promise<int> first;
    std::future<int> direct = first.get_future();
    const std::vector<int> values{3, -1, 9, 4};
    fulfil_largest(std::move(first), values);
    CHECK(direct.get() == 9);

    std::promise<int> second;
    std::future<int> threaded = second.get_future();
    const std::vector<int> negatives{-7, -2, -9};
    const std::jthread worker([&, promise = std::move(second)]() mutable {
        try {
            fulfil_largest(std::move(promise), negatives);
        } catch (...) {
        }
    });
    CHECK(threaded.get() == -2);
}

TEST_CASE("fulfil_largest delivers an exception for an empty vector") {
    std::promise<int> promise;
    std::future<int> result = promise.get_future();
    REQUIRE_NOTHROW(fulfil_largest(std::move(promise), {}));
    REQUIRE_THROWS_AS(result.get(), std::invalid_argument);
}

namespace {
struct Tracked {
    static inline int copies = 0;
    int id;
    explicit Tracked(int i) : id(i) {}
    Tracked(const Tracked& other) : id(other.id) { ++copies; }
    Tracked(Tracked&& other) noexcept : id(other.id) {}
    Tracked& operator=(const Tracked&) = default;
    Tracked& operator=(Tracked&&) noexcept = default;
};
}  // namespace

TEST_CASE("append_all appends every argument in order, constructing elements") {
    std::vector<std::string> words{"a"};
    std::string kept = "keep me";
    append_all(words, kept, "literal", std::string{"temporary"});
    CHECK(words == std::vector<std::string>{"a", "keep me", "literal", "temporary"});
    CHECK(kept == "keep me");
    append_all(words);
    CHECK(words.size() == 4);
}

TEST_CASE("append_all moves what may be moved and copies only named variables") {
    std::vector<std::unique_ptr<int>> owners;
    auto second = std::make_unique<int>(2);
    append_all(owners, std::make_unique<int>(1), std::move(second));
    REQUIRE(owners.size() == 2);
    CHECK(*owners[0] == 1);
    CHECK(*owners[1] == 2);
    CHECK(second == nullptr);

    std::vector<Tracked> items;
    items.reserve(3);
    Tracked named{7};
    Tracked::copies = 0;
    append_all(items, Tracked{5}, std::move(named));
    CHECK(Tracked::copies == 0);
    Tracked lasting{9};
    append_all(items, lasting);
    CHECK(Tracked::copies == 1);
    REQUIRE(items.size() == 3);
    CHECK(items[2].id == 9);
}

TEST_CASE("logged_call returns the result and records entry and exit") {
    std::vector<std::string> log;
    const int sum = logged_call(log, "sum", [](int a, int b) { return a + b; }, 2, 3);
    CHECK(sum == 5);
    CHECK(log == std::vector<std::string>{"enter sum", "leave sum"});

    log.clear();
    int inside = 0;
    logged_call(log, "void", [&] { inside = static_cast<int>(log.size()); });
    CHECK(inside == 1);  // "enter" was written before the call
    CHECK(log == std::vector<std::string>{"enter void", "leave void"});
}

TEST_CASE("logged_call forwards move-only values and keeps reference results") {
    std::vector<std::string> log;
    auto owned = logged_call(
        log, "pass", [](std::unique_ptr<int> p) { return p; }, std::make_unique<int>(4));
    REQUIRE(owned != nullptr);
    CHECK(*owned == 4);

    int target = 1;
    int& alias = logged_call(log, "ref", [](int& x) -> int& { return x; }, target);
    alias = 42;
    CHECK(target == 42);

    Tracked named{3};
    Tracked::copies = 0;
    logged_call(log, "look", [](const Tracked&) {}, named);
    CHECK(Tracked::copies == 0);
}

TEST_CASE("logged_call records an error and rethrows the same exception") {
    std::vector<std::string> log;
    REQUIRE_THROWS_AS(
        logged_call(log, "boom", []() -> int { throw std::out_of_range("deep"); }),
        std::out_of_range);
    CHECK(log == std::vector<std::string>{"enter boom", "error boom"});
}

TEST_CASE("start_each returns a future per job, in order, with all jobs running at once") {
    std::atomic<int> arrived{0};
    std::vector<std::function<int()>> jobs;
    for (int i = 0; i < 4; ++i) {
        jobs.emplace_back([&arrived, i] {
            ++arrived;
            return eventually([&] { return arrived.load() == 4; }) ? i * 10 : -1;
        });
    }
    std::vector<std::jthread> threads;
    auto results = start_each(std::move(jobs), threads);
    CHECK(threads.size() == 4);
    REQUIRE(results.size() == 4);
    for (int i = 0; i < 4; ++i) CHECK(results[static_cast<std::size_t>(i)].get() == i * 10);
}

TEST_CASE("start_each does not wait, and a throwing job surfaces from get") {
    std::promise<void> release;
    std::shared_future<void> released = release.get_future().share();
    std::vector<std::jthread> threads;
    std::vector<std::function<int()>> jobs;
    jobs.emplace_back([released]() -> int {
        // Falls through after 5 s only if start_each wrongly waits for its jobs.
        return released.wait_for(std::chrono::seconds(5)) == std::future_status::ready ? 1 : 0;
    });
    jobs.emplace_back([]() -> int { throw std::runtime_error("job failed"); });

    auto results = start_each(std::move(jobs), threads);
    release.set_value();
    REQUIRE(results.size() == 2);
    CHECK(results[0].get() == 1);
    CHECK_THROWS_AS(results[1].get(), std::runtime_error);
}

TEST_CASE("Chores calls nothing until asked, then each call once, in order") {
    Chores chores;
    CHECK(chores.pending() == 0);
    std::vector<std::string> done;
    chores.add([&done](int n) { done.push_back("sweep " + std::to_string(n)); }, 2);
    chores.add(
        [&done](const std::string& who) {
            done.push_back("phone " + who);
            return who.size();
        },
        std::string{"ada"});
    CHECK(done.empty());
    CHECK(chores.pending() == 2);
    chores.run_all();
    CHECK(done == std::vector<std::string>{"sweep 2", "phone ada"});
    CHECK(chores.pending() == 0);
    chores.run_all();
    CHECK(done.size() == 2);
}

TEST_CASE("Chores owns what it was given, move-only things included") {
    Chores chores;
    int total = 0;
    {
        auto bonus = std::make_unique<int>(10);
        std::string name = "temporary";
        chores.add(
            [&total, held = std::move(bonus)](std::unique_ptr<int> extra) {
                total += *held + *extra;
            },
            std::make_unique<int>(5));
        chores.add([&total](const std::string& s) { total += static_cast<int>(s.size()); }, name);
        name = "changed after add";
    }
    chores.run_all();
    CHECK(total == 10 + 5 + 9);
}

TEST_CASE("Chores gives a std::ref argument the caller's own variable") {
    Chores chores;
    int mine = 1;
    int copied = 1;
    chores.add([](int& n) { n += 100; }, std::ref(mine));
    chores.add([](int n) { return n + 100; }, copied);
    mine = 5;  // the call has not happened yet, so it will see this
    chores.run_all();
    CHECK(mine == 105);
    CHECK(copied == 1);
}
