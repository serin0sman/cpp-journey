#include "exercises.hpp"

#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

using Words = std::vector<std::string>;

namespace {

// Long enough that the characters live on the heap, not inside the string
// (true of libstdc++ and libc++; the language does not promise it).
std::string long_word(char fill) { return std::string(64, fill); }

std::vector<const char*> addresses(const Words& words) {
    std::vector<const char*> result;
    for (const std::string& word : words) {
        result.push_back(word.data());
    }
    return result;
}

}  // namespace

TEST_CASE("take_all hands over the strings without copying them", "[ex1]") {
    Words source{long_word('a'), long_word('b'), long_word('c')};
    const Words expected = source;
    const auto before = addresses(source);

    const Words taken = take_all(source);
    CHECK(taken == expected);
    CHECK(addresses(taken) == before);
    CHECK(source.empty());

    Words nothing;
    CHECK(take_all(nothing).empty());
}

TEST_CASE("deliver keeps a moved message without copying it", "[ex2]") {
    Mailbox box;
    std::string text = long_word('m');
    const char* where = text.data();
    box.deliver(std::move(text));
    REQUIRE(box.messages().size() == 1);
    CHECK(box.messages()[0] == long_word('m'));
    CHECK(box.messages()[0].data() == where);
}

TEST_CASE("deliver leaves a message that was not moved alone", "[ex2]") {
    Mailbox box;
    const std::string keep = long_word('k');
    box.deliver(keep);
    box.deliver("short");
    REQUIRE(box.messages().size() == 2);
    CHECK(box.messages()[0] == keep);
    CHECK(box.messages()[1] == "short");
    CHECK(keep == long_word('k'));
}

TEST_CASE("concatenate moves every string into the result", "[ex3]") {
    Words first{long_word('a'), long_word('b')};
    Words second{long_word('c'), long_word('d'), long_word('e')};
    auto before = addresses(first);
    const auto more = addresses(second);
    before.insert(before.end(), more.begin(), more.end());

    const Words joined = concatenate(std::move(first), std::move(second));
    REQUIRE(joined.size() == 5);
    CHECK(joined.front() == long_word('a'));
    CHECK(joined.back() == long_word('e'));
    CHECK(addresses(joined) == before);
}

TEST_CASE("concatenate leaves arguments that were not moved alone", "[ex3]") {
    const Words first{"x"};
    const Words second{long_word('y')};
    CHECK(concatenate(first, second) == Words{"x", long_word('y')});
    CHECK(first == Words{"x"});
    CHECK(second == Words{long_word('y')});
    CHECK(concatenate({}, {}).empty());
}

TEST_CASE("JobQueue passes the same job objects through, oldest first", "[ex4]") {
    JobQueue queue;
    CHECK(queue.size() == 0);
    CHECK(queue.take() == nullptr);

    auto first = std::make_unique<std::string>("first");
    auto second = std::make_unique<std::string>("second");
    const std::string* first_address = first.get();
    const std::string* second_address = second.get();
    queue.submit(std::move(first));
    queue.submit(std::move(second));
    CHECK(queue.size() == 2);

    CHECK(queue.take().get() == first_address);
    const auto taken = queue.take();
    CHECK(taken.get() == second_address);
    REQUIRE(taken != nullptr);
    CHECK(*taken == "second");
    CHECK(queue.size() == 0);
    CHECK(queue.take() == nullptr);
}

TEST_CASE("Buffer starts as zeros", "[ex5]") {
    Buffer buffer(4);
    REQUIRE(buffer.size() == 4);
    REQUIRE(buffer.data() != nullptr);
    for (std::size_t i = 0; i < buffer.size(); ++i) {
        CHECK(buffer.data()[i] == 0);
    }
}

TEST_CASE("copying a Buffer gives an independent array", "[ex5]") {
    Buffer original(3);
    REQUIRE(original.data() != nullptr);
    original.data()[0] = 7;
    original.data()[2] = 9;

    Buffer copy = original;
    REQUIRE(copy.size() == 3);
    CHECK(copy.data() != original.data());
    CHECK(copy.data()[0] == 7);
    CHECK(copy.data()[2] == 9);
    copy.data()[0] = 1;
    CHECK(original.data()[0] == 7);

    Buffer assigned(1);
    assigned = original;
    REQUIRE(assigned.size() == 3);
    CHECK(assigned.data() != original.data());
    CHECK(assigned.data()[0] == 7);

    Buffer& alias = assigned;
    assigned = alias;
    REQUIRE(assigned.size() == 3);
    CHECK(assigned.data()[2] == 9);
}

TEST_CASE("moving a Buffer takes the array instead of copying it", "[ex5]") {
    Buffer source(3);
    source.data()[1] = 5;
    const int* array = source.data();

    Buffer built = std::move(source);
    CHECK(built.data() == array);
    CHECK(built.size() == 3);
    CHECK(source.data() == nullptr);
    CHECK(source.size() == 0);

    Buffer target(2);
    target = std::move(built);
    CHECK(target.data() == array);
    CHECK(target.size() == 3);
    CHECK(target.data()[1] == 5);
    CHECK(built.data() != array);
}

TEST_CASE("a vector moves Buffers when it grows", "[ex5]") {
    CHECK(std::is_nothrow_move_constructible_v<Buffer>);
    std::vector<Buffer> buffers;
    buffers.emplace_back(2);
    const int* array = buffers[0].data();
    buffers.reserve(buffers.capacity() + 10);
    CHECK(buffers[0].data() == array);
    CHECK(buffers[0].size() == 2);
}
