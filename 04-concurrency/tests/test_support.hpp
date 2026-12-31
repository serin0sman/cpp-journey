#pragma once

// Helpers for the acceptance tests. Nothing here is part of the workpool contract: it only
// turns "the tests hang" into "this test failed, and here is where to look".

#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <future>
#include <latch>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>

namespace test_support {

// How long a call that should stay blocked is watched.
inline constexpr std::chrono::milliseconds kStillBlocked{150};
// How long a call that should return is given. Not a speed requirement: a correct
// implementation needs microseconds, so only a stuck one gets anywhere near this.
inline constexpr std::chrono::seconds kWakeLimit{5};
// How long a whole test may run before it counts as hung.
inline constexpr std::chrono::seconds kHangLimit{15};

inline bool under_debugger() {
    std::ifstream status("/proc/self/status");
    for (std::string line; std::getline(status, line);) {
        if (line.rfind("TracerPid:", 0) == 0) {
            return line.find_first_not_of(" \t0", 10) != std::string::npos;
        }
    }
    return false;
}

// A hung join() or destructor cannot be interrupted, so after `limit` the watchdog prints
// `hint` and ends this test's process as a failure. Declare it first in a test, so that it
// is destroyed last. It does nothing under a debugger, so you can inspect a hang there.
class Watchdog {
public:
    explicit Watchdog(const char* hint, std::chrono::seconds limit = kHangLimit)
        : thread_([this, hint, limit] {
              std::unique_lock lock{mutex_};
              if (finished_.wait_for(lock, limit, [this] { return done_; }) || under_debugger()) {
                  return;
              }
              std::fprintf(stderr,
                           "\nHANG: this test was still running after %lld s.\n%s\n"
                           "To see where each thread is stuck, run the test under gdb and type:"
                           " thread apply all bt\n",
                           static_cast<long long>(limit.count()), hint);
              std::fflush(stdout);
              std::_Exit(EXIT_FAILURE);
          }) {}

    ~Watchdog() {
        {
            const std::lock_guard lock{mutex_};
            done_ = true;
        }
        finished_.notify_one();
        thread_.join();
    }

    Watchdog(const Watchdog&) = delete;
    Watchdog& operator=(const Watchdog&) = delete;

private:
    std::mutex mutex_;
    std::condition_variable finished_;
    bool done_ = false;
    std::thread thread_;  // last member: it uses the ones above
};

// A blocking call on its own thread. Unlike std::async, destroying this never waits: a
// stuck call is abandoned, so that the failed check gets reported. Since it may then
// outlive the test, the callable must own what it touches (capture a shared_ptr by value).
template <class R>
class BackgroundCall {
public:
    template <class F>
    explicit BackgroundCall(F function) {
        auto entered = std::make_shared<std::latch>(1);
        std::packaged_task<R()> task([entered, body = std::move(function)]() mutable {
            entered->count_down();
            return body();
        });
        result_ = task.get_future();
        thread_ = std::thread(std::move(task));
        entered->wait();  // so "still blocked" never just means "not started yet"
    }

    ~BackgroundCall() {
        if (!thread_.joinable()) return;
        if (finished_within(std::chrono::milliseconds{0})) {
            thread_.join();
        } else {
            thread_.detach();
        }
    }

    BackgroundCall(const BackgroundCall&) = delete;
    BackgroundCall& operator=(const BackgroundCall&) = delete;

    bool finished_within(std::chrono::milliseconds limit) const {
        return result_.wait_for(limit) == std::future_status::ready;
    }

    R get() {
        if (thread_.joinable()) thread_.join();
        return result_.get();
    }

private:
    std::future<R> result_;
    std::thread thread_;
};

}  // namespace test_support
