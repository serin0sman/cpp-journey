#include "probe.hpp"

#include <cstddef>
#include <cstdint>
#include <stdexcept>

// Exercise 5. libFuzzer calls this function over and over with inputs it makes
// up. It supplies main() itself when you link with -fsanitize=fuzzer.
//
// YOUR TASK: (exercise 5) hand exactly these bytes to probe_decode, once, and
// return 0.
extern "C" int LLVMFuzzerTestOneInput([[maybe_unused]] const std::uint8_t* data,
                                      [[maybe_unused]] std::size_t size) {
    throw std::logic_error("TODO: LLVMFuzzerTestOneInput");
}
