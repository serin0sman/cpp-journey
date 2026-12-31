#include "exercises.hpp"

#include <catch2/catch_test_macros.hpp>

#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <filesystem>
#include <system_error>
#include <thread>

using namespace std::chrono_literals;
using Kind = ChildResult::Kind;

namespace {

bool is_open(int fd) { return ::fcntl(fd, F_GETFD) != -1; }

// A pipe that does not depend on the exercises.
struct RawPipe {
    int ends[2] = {-1, -1};
    RawPipe() { REQUIRE(::pipe(ends) == 0); }
    RawPipe(const RawPipe&) = delete;
    RawPipe& operator=(const RawPipe&) = delete;
    ~RawPipe() {
        close_read();
        close_write();
    }
    int read_end() const { return ends[0]; }
    int write_end() const { return ends[1]; }
    void send() const { REQUIRE(::write(ends[1], "x", 1) == 1); }
    void close_read() { shut(ends[0]); }
    void close_write() { shut(ends[1]); }
    static void shut(int& fd) {
        if (fd >= 0) {
            ::close(fd);
            fd = -1;
        }
    }
};

// Forks a child that runs `body` once it is told nothing else; kills it if a
// test leaves it behind. The child reports readiness through a pipe.
class Child {
public:
    template <typename Body>
    explicit Child(Body body) {
        RawPipe ready;
        pid_ = ::fork();
        REQUIRE(pid_ >= 0);
        if (pid_ == 0) {
            body(ready.write_end());
            ::_exit(99);
        }
        ready.close_write();
        char byte = 0;
        REQUIRE(::read(ready.read_end(), &byte, 1) == 1);
    }
    Child(const Child&) = delete;
    Child& operator=(const Child&) = delete;
    ~Child() {
        int status = 0;
        if (::waitpid(pid_, &status, WNOHANG) == 0) {
            ::kill(pid_, SIGKILL);
            ::waitpid(pid_, &status, 0);
        }
    }
    pid_t pid() const { return pid_; }
    bool reaped() const {
        int status = 0;
        return ::waitpid(pid_, &status, WNOHANG) == -1 && errno == ECHILD;
    }

private:
    pid_t pid_ = -1;
};

void ready(int fd) {
    if (::write(fd, "r", 1) != 1) {
        ::_exit(98);
    }
}

// Writes all of `data` without using the exercises.
void put(int fd, std::string_view data) {
    while (!data.empty()) {
        const ssize_t n = ::write(fd, data.data(), data.size());
        if (n <= 0) {
            ::_exit(97);
        }
        data.remove_prefix(static_cast<std::size_t>(n));
    }
}

std::ptrdiff_t open_descriptors() {
    const std::filesystem::directory_iterator all("/proc/self/fd");
    return std::distance(begin(all), end(all));
}

}  // namespace

TEST_CASE("exercise 1: Fd closes what it owns", "[ex1]") {
    RawPipe p;
    const int raw = ::dup(p.read_end());
    {
        const Fd owner(raw);
        CHECK(owner.get() == raw);
    }
    CHECK_FALSE(is_open(raw));
    CHECK(Fd{}.get() == -1);
}

TEST_CASE("exercise 1: Fd moves and releases ownership", "[ex1]") {
    RawPipe p;
    const int a = ::dup(p.read_end());
    const int b = ::dup(p.read_end());
    Fd first(a);
    Fd second(std::move(first));
    CHECK(first.get() == -1);
    CHECK(second.get() == a);

    Fd third(b);
    third = std::move(second);
    CHECK_FALSE(is_open(b));
    CHECK(third.get() == a);

    CHECK(third.release() == a);
    CHECK(third.get() == -1);
    CHECK(is_open(a));
    third.reset(a);
    third.reset();
    CHECK_FALSE(is_open(a));
}

TEST_CASE("exercise 2: a pipe carries every byte", "[ex2]") {
    auto [in, out] = make_pipe();
    CHECK((::fcntl(in.get(), F_GETFD) & FD_CLOEXEC) != 0);
    CHECK((::fcntl(out.get(), F_GETFD) & FD_CLOEXEC) != 0);

    std::string data(1 << 20, 'z');  // far more than a pipe holds
    data[1000] = '\0';
    std::thread writer([&data, fd = std::move(out)]() mutable {
        try {
            write_all(fd.get(), data);
        } catch (...) {
        }
        fd.reset();
    });
    std::string got;
    try {
        got = read_all(in.get());
    } catch (...) {
        in.reset();
    }
    writer.join();
    CHECK(got == data);
}

TEST_CASE("exercise 2: failures become std::system_error", "[ex2]") {
    CHECK_THROWS_AS(write_all(-1, "x"), std::system_error);
    CHECK_THROWS_AS(read_all(-1), std::system_error);
}

TEST_CASE("exercise 3: run_in_child reports how the child ended", "[ex3]") {
    int untouched = 1;
    CHECK(run_in_child([&] {
              untouched = 2;
              return 7;
          }) == ChildResult{Kind::exited, 7});
    CHECK(untouched == 1);
    CHECK(run_in_child([] { return 0; }) == ChildResult{Kind::exited, 0});
    CHECK(run_in_child([] { return ::raise(SIGKILL); }) == ChildResult{Kind::signaled, SIGKILL});
    CHECK(run_in_child([]() -> int { throw 1; }) == ChildResult{Kind::exited, 70});
}

TEST_CASE("exercise 4: drain keeps every writer moving", "[ex4]") {
    const std::string first(200'000, 'a');  // each is more than a pipe holds
    const std::string second(200'000, 'b');
    RawPipe a;
    RawPipe b;
    const Child writer([&](int fd) {
        a.close_read();  // so that a parent that dies takes the writer with it (SIGPIPE)
        b.close_read();
        ready(fd);
        put(b.write_end(), second);
        put(a.write_end(), first);
        put(b.write_end(), "end");
        ::_exit(0);
    });
    a.close_write();
    b.close_write();
    const int fds[] = {a.read_end(), b.read_end()};
    const Drained got = drain(fds, 10'000ms);
    CHECK_FALSE(got.timed_out);
    REQUIRE(got.text.size() == 2);
    CHECK(got.text[0] == first);
    CHECK(got.text[1] == second + "end");
}

TEST_CASE("exercise 4: drain sees end of file, with or without data", "[ex4]") {
    RawPipe a;
    RawPipe b;
    put(a.write_end(), "xy");
    a.close_write();
    b.close_write();
    const int fds[] = {a.read_end(), b.read_end()};
    const Drained got = drain(fds, 10'000ms);
    CHECK_FALSE(got.timed_out);
    CHECK(got.text == std::vector<std::string>{"xy", ""});
}

TEST_CASE("exercise 4: drain gives up at the deadline", "[ex4]") {
    RawPipe silent;  // the write end stays open
    RawPipe closed;
    put(silent.write_end(), "xy");
    closed.close_write();
    const int fds[] = {silent.read_end(), closed.read_end()};
    const Drained got = drain(fds, 500ms);
    CHECK(got.timed_out);
    CHECK(got.text == std::vector<std::string>{"xy", ""});
}

TEST_CASE("exercise 4: new data does not restart the deadline", "[ex4]") {
    RawPipe a;
    const Child chatty([&](int fd) {
        a.close_read();
        ready(fd);
        while (true) {
            put(a.write_end(), ".");
            ::usleep(10'000);
        }
    });
    const int fds[] = {a.read_end()};
    const Drained got = drain(fds, 500ms);  // never returns if each byte restarts it
    CHECK(got.timed_out);
    REQUIRE(got.text.size() == 1);
    CHECK_FALSE(got.text[0].empty());
}

TEST_CASE("exercise 5: stop_child lets a child leave politely", "[ex5]") {
    const Child plain([](int fd) {
        ready(fd);
        while (true) {
            ::pause();
        }
    });
    CHECK(stop_child(plain.pid(), 5000ms) == ChildResult{Kind::signaled, SIGTERM});
    CHECK(plain.reaped());

    const Child tidy([](int fd) {
        ::signal(SIGTERM, [](int) { ::_exit(3); });
        ready(fd);
        while (true) {
            ::pause();
        }
    });
    CHECK(stop_child(tidy.pid(), 5000ms) == ChildResult{Kind::exited, 3});
}

TEST_CASE("exercise 5: stop_child insists when ignored", "[ex5]") {
    const Child stubborn([](int fd) {
        ::signal(SIGTERM, SIG_IGN);
        ready(fd);
        while (true) {
            ::pause();
        }
    });
    CHECK(stop_child(stubborn.pid(), 100ms) == ChildResult{Kind::signaled, SIGKILL});
    CHECK(stubborn.reaped());

    const Child gone([](int fd) {
        ready(fd);
        ::_exit(5);
    });
    siginfo_t info{};
    REQUIRE(::waitid(P_PID, static_cast<id_t>(gone.pid()), &info, WEXITED | WNOWAIT) == 0);
    CHECK(stop_child(gone.pid(), 100ms) == ChildResult{Kind::exited, 5});
}

TEST_CASE("exercise 6: pipeline connects two programs", "[ex6]") {
    const std::ptrdiff_t before = open_descriptors();

    const PipelineResult sorted = pipeline({"printf", "b\\na\\n"}, {"sort"});
    CHECK(sorted.output == "a\nb\n");
    CHECK(sorted.first_status == 0);
    CHECK(sorted.second_status == 0);

    CHECK(pipeline({"printf", "%s", "a  b; echo $HOME"}, {"cat"}).output == "a  b; echo $HOME");
    CHECK(pipeline({"head", "-c", "300000", "/dev/zero"}, {"cat"}).output ==
          std::string(300000, '\0'));
    CHECK(pipeline({"yes"}, {"head", "-n", "3"}).output == "y\ny\ny\n");

    CHECK(open_descriptors() == before);
    int status = 0;
    CHECK(::waitpid(-1, &status, WNOHANG) == -1);
}

TEST_CASE("exercise 6: pipeline reports statuses", "[ex6]") {
    CHECK(pipeline({"false"}, {"cat"}).first_status == 1);
    CHECK(pipeline({"true"}, {"false"}).second_status == 1);
    CHECK(pipeline({"sh", "-c", "kill -9 $$"}, {"cat"}).first_status == 128 + SIGKILL);
    const PipelineResult missing = pipeline({"no-such-program-lesson05"}, {"cat"});
    CHECK(missing.first_status == 127);
    CHECK(missing.output.empty());
}
