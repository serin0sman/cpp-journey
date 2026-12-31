#include "exercises.hpp"

#include <algorithm>
#include <stdexcept>

// Every function here has a defect that a sanitizer reports. Run the tests,
// read the report, fix the cause (not the symptom).

// YOUR TASK: (exercise 1)
long sum_last(const int* data, std::size_t size, std::size_t count) {
    long total = 0;
    for (std::size_t i = size - count; i <= size; ++i) {
        total += data[i];
    }
    return total;
}

// YOUR TASK: (exercise 2a)
std::string_view file_suffix(std::string path) {
    const std::size_t dot = path.rfind('.');
    if (dot == std::string::npos) {
        return {};
    }
    return std::string_view(path).substr(dot + 1);
}

// YOUR TASK: (exercise 2b)
std::string duplicate_first(std::vector<std::string>& names, const std::string& tag) {
    const std::string& first = names.front();
    names.push_back(first + tag);
    return first;
}

// YOUR TASK: (exercise 3)
SampleLog::SampleLog(std::size_t capacity) : data_(new int[capacity]), capacity_(capacity) {}

bool SampleLog::add(int value) {
    if (size_ == capacity_) {
        return false;
    }
    data_[size_] = value;
    ++size_;
    return true;
}

std::size_t SampleLog::size() const { return size_; }

int SampleLog::at(std::size_t i) const {
    if (i >= size_) {
        throw std::out_of_range("SampleLog::at");
    }
    return data_[i];
}

// YOUR TASK: (exercise 4)
std::int64_t total_bytes(std::int32_t records, std::int32_t record_size) {
    return records * record_size;
}
