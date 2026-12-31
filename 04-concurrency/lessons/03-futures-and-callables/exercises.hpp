#pragma once
// Lesson 04-03: futures and callables. tests.cpp is the spec; do not edit it.

#include <cstddef>
#include <functional>
#include <future>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

// Exercise 1: named binary operations.
class CommandTable {
public:
    using Command = std::function<int(int, int)>;

    void add(std::string name, Command command);  // a repeated name replaces the old one
    // The command's result, or nullopt if there is no command of that name.
    std::optional<int> run(std::string_view name, int a, int b) const;
    std::size_t size() const;

private:
    // YOUR TASK:
};

// Exercise 2
// Deliver the largest element of `values` through `promise`. If `values` is empty,
// deliver a std::invalid_argument exception instead. The function itself returns
// normally in both cases.
void fulfil_largest(std::promise<int> promise, const std::vector<int>& values);

// Exercise 3
// Append one element per argument, in order, each constructed from that argument:
// temporaries and std::move'd arguments are moved, named variables are copied.
template <class T, class... Args>
void append_all([[maybe_unused]] std::vector<T>& out, [[maybe_unused]] Args&&... args) {
    // YOUR TASK:
    throw std::logic_error("TODO: append_all");
}

// Exercise 4
// Append "enter <name>" to log, then call f(args...). If it returns, append
// "leave <name>" and give back its result (same type: value, reference or void).
// If it throws, append "error <name>" and let the same exception carry on.
// f and args are forwarded: move-only arguments work and nothing is copied on the way
// (an extra move of a returned value is fine).
template <class F, class... Args>
std::invoke_result_t<F, Args...> logged_call([[maybe_unused]] std::vector<std::string>& log,
                                             [[maybe_unused]] std::string_view name,
                                             [[maybe_unused]] F&& f,
                                             [[maybe_unused]] Args&&... args) {
    // YOUR TASK:
    throw std::logic_error("TODO: logged_call");
}

// Exercise 5
// Give every job its own new thread, without waiting for any job to finish, and append
// those threads to `threads` (the caller owns them). result[i].get() gives what jobs[i] returned, or
// rethrows what it threw. Do not wait for the jobs here.
std::vector<std::future<int>> start_each(std::vector<std::function<int()>> jobs,
                                         std::vector<std::jthread>& threads);

// Exercise 6: calls noted now and made later. The calls do not throw.
class Chores {
public:
    // Keep the call f(arg) for later; call nothing yet. f and arg now belong to this
    // object, so move-only ones work and the caller's own variables may disappear.
    // A caller who passes std::ref(x) means: give the call my x, not a copy.
    template <class F, class A>
    void add([[maybe_unused]] F f, [[maybe_unused]] A arg) {
        // YOUR TASK:
        throw std::logic_error("TODO: Chores::add");
    }

    // Make every stored call exactly once, in the order added, moving arg into it, then
    // forget them. Return values are thrown away.
    void run_all();
    std::size_t pending() const;

private:
    // YOUR TASK:
};
