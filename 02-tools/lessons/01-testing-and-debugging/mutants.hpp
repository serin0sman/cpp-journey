#pragma once
// The implementations your checkers from exercises 2, 3 and 5 are run against:
// the honest ones, and several impostors with one defect apiece.
// SPOILERS. Open this only when an impostor keeps getting past you.

#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

namespace mutants {

namespace detail {
inline bool leap(int year) { return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0); }

inline int table_days(int month) {
    static constexpr int table[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return table[month - 1];
}

inline void require_month(int month) {
    if (month < 1 || month > 12) {
        throw std::out_of_range("month");
    }
}
}  // namespace detail

inline int days_honest(int year, int month) {
    detail::require_month(month);
    return month == 2 && detail::leap(year) ? 29 : detail::table_days(month);
}

inline int days_1(int year, int month) {  // every fourth year is leap
    detail::require_month(month);
    return month == 2 && year % 4 == 0 ? 29 : detail::table_days(month);
}

inline int days_2(int year, int month) {  // no century is leap
    detail::require_month(month);
    return month == 2 && year % 4 == 0 && year % 100 != 0 ? 29 : detail::table_days(month);
}

inline int days_3(int /*year*/, int month) {  // February never changes
    detail::require_month(month);
    return detail::table_days(month);
}

inline int days_4(int year, int month) {  // months simply alternate
    detail::require_month(month);
    if (month == 2) {
        return detail::leap(year) ? 29 : 28;
    }
    return month % 2 == 1 ? 31 : 30;
}

inline int days_5(int year, int month) {  // bad month gives 0, no exception
    return month < 1 || month > 12 ? 0 : days_honest(year, month);
}

inline int days_6(int year, int month) {  // wrong exception type
    if (month < 1 || month > 12) {
        throw std::invalid_argument("month");
    }
    return days_honest(year, month);
}

inline int days_7(int year, int month) {  // only the lower bound is checked
    return month > 12 ? 31 : days_honest(year, month);
}

class StackHonest {
public:
    explicit StackHonest(std::size_t capacity) : capacity_(capacity) {}
    bool push(int value) {
        if (items_.size() >= capacity_) {
            return false;
        }
        items_.push_back(value);
        return true;
    }
    std::optional<int> pop() {
        if (items_.empty()) {
            return std::nullopt;
        }
        const int top = items_.back();
        items_.pop_back();
        return top;
    }
    std::size_t size() const { return items_.size(); }

private:
    std::size_t capacity_;
    std::vector<int> items_;
};

class Stack1 {  // holds one value too many
public:
    explicit Stack1(std::size_t capacity) : inner_(capacity + 1) {}
    bool push(int value) { return inner_.push(value); }
    std::optional<int> pop() { return inner_.pop(); }
    std::size_t size() const { return inner_.size(); }

private:
    StackHonest inner_;
};

class Stack2 {  // oldest first: a queue
public:
    explicit Stack2(std::size_t capacity) : capacity_(capacity) {}
    bool push(int value) {
        if (items_.size() >= capacity_) {
            return false;
        }
        items_.push_back(value);
        return true;
    }
    std::optional<int> pop() {
        if (items_.empty()) {
            return std::nullopt;
        }
        const int oldest = items_.front();
        items_.erase(items_.begin());
        return oldest;
    }
    std::size_t size() const { return items_.size(); }

private:
    std::size_t capacity_;
    std::vector<int> items_;
};

class Stack3 {  // popping an empty stack yields 0
public:
    explicit Stack3(std::size_t capacity) : inner_(capacity) {}
    bool push(int value) { return inner_.push(value); }
    std::optional<int> pop() { return inner_.pop().value_or(0); }
    std::size_t size() const { return inner_.size(); }

private:
    StackHonest inner_;
};

class Stack4 {  // size() never goes down
public:
    explicit Stack4(std::size_t capacity) : inner_(capacity) {}
    bool push(int value) {
        const bool stored = inner_.push(value);
        count_ += stored ? 1U : 0U;
        return stored;
    }
    std::optional<int> pop() { return inner_.pop(); }
    std::size_t size() const { return count_; }

private:
    StackHonest inner_;
    std::size_t count_ = 0;
};

class Stack5 {  // claims success when full
public:
    explicit Stack5(std::size_t capacity) : inner_(capacity) {}
    bool push(int value) {
        inner_.push(value);
        return true;
    }
    std::optional<int> pop() { return inner_.pop(); }
    std::size_t size() const { return inner_.size(); }

private:
    StackHonest inner_;
};

class Stack6 {  // all objects share one storage
public:
    explicit Stack6(std::size_t capacity) : capacity_(capacity) {}
    bool push(int value) {
        if (items().size() >= capacity_) {
            return false;
        }
        items().push_back(value);
        return true;
    }
    std::optional<int> pop() {
        if (items().empty()) {
            return std::nullopt;
        }
        const int top = items().back();
        items().pop_back();
        return top;
    }
    std::size_t size() const { return items().size(); }

private:
    static std::vector<int>& items() {
        static std::vector<int> shared;
        return shared;
    }
    std::size_t capacity_;
};

class Stack7 {  // a rejected push still overwrites the top
public:
    explicit Stack7(std::size_t capacity) : inner_(capacity), capacity_(capacity) {}
    bool push(int value) {
        if (inner_.size() == capacity_ && capacity_ > 0) {
            inner_.pop();
            inner_.push(value);
            return false;
        }
        return inner_.push(value);
    }
    std::optional<int> pop() { return inner_.pop(); }
    std::size_t size() const { return inner_.size(); }

private:
    StackHonest inner_;
    std::size_t capacity_;
};

namespace detail {
inline double sum(const std::vector<double>& values) {
    double total = 0.0;
    for (const double value : values) {
        total += value;
    }
    return total;
}

inline double over(double total, std::size_t count) {
    return count == 0 ? std::numeric_limits<double>::quiet_NaN()
                      : total / static_cast<double>(count);
}
}  // namespace detail

inline double mean_forward(const std::vector<double>& values) {
    return detail::over(detail::sum(values), values.size());
}

inline double mean_backward(const std::vector<double>& values) {
    double total = 0.0;
    for (auto it = values.rbegin(); it != values.rend(); ++it) {
        total += *it;
    }
    return detail::over(total, values.size());
}

inline double mean_1(const std::vector<double>& values) {  // adds in float
    float total = 0.0F;
    for (const double value : values) {
        total += static_cast<float>(value);
    }
    return detail::over(static_cast<double>(total), values.size());
}

inline double mean_2(const std::vector<double>& values) {  // drops fractions, as an int sum would
    double total = 0.0;
    for (const double value : values) {
        total += std::trunc(value);
    }
    return detail::over(total, values.size());
}

inline double mean_3(const std::vector<double>& values) {  // silently skips NaN
    double total = 0.0;
    std::size_t count = 0;
    for (const double value : values) {
        if (!std::isnan(value)) {
            total += value;
            ++count;
        }
    }
    return detail::over(total, count);
}

inline double mean_4(const std::vector<double>& values) {  // empty input gives 0
    return values.empty() ? 0.0 : mean_forward(values);
}

inline double mean_5(const std::vector<double>& values) {  // divides by one too many
    return values.empty() ? mean_forward(values)
                          : detail::sum(values) / static_cast<double>(values.size() + 1);
}

inline double mean_6(const std::vector<double>& values) {  // one part in a billion high
    return mean_forward(values) * (1.0 + 1e-9);
}

inline double mean_7(const std::vector<double>& values) {  // always a billionth high
    return mean_forward(values) + 1e-9;
}

}  // namespace mutants
