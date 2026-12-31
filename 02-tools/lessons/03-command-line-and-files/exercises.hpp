#pragma once
// Lesson 03 (module 02): command line and files.
// Together these make `tally`, a small cousin of the Unix `wc` program.

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// The command line was wrong. what() names the offending argument.
class UsageError : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

// A file could not be read or written. what() contains the path and the reason.
class FileError : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

// Exercise 1. `args` excludes the program name.
//   --lines --words --bytes   which counts to show; none given means all three
//   --max-bytes N             N is the next argument: digits only, fits 64 bits
//   --                        everything after it is a file name, even "--x"
// Anything else starting with "--" is unknown. Every other argument is a file.
// Throws UsageError for: an unknown option, a missing or bad value, the same
// option twice, or no file at all.
struct TallyOptions {
    bool lines = false;
    bool words = false;
    bool bytes = false;
    std::optional<std::uint64_t> max_bytes;
    std::vector<std::string> files;
};
TallyOptions parse_tally_args(const std::vector<std::string_view>& args);

// Exercise 2. The first of: `flag` if present; the environment variable
// `env_name` if set and not empty; `fallback`.
std::string pick_setting(const std::optional<std::string>& flag, const std::string& env_name,
                         const std::string& fallback);

// Exercise 3. lines = number of '\n' bytes; words = runs of non-whitespace
// bytes; bytes = the exact file size. Throws FileError if `path` cannot be read
// (missing, or a directory, ...).
struct TextCounts {
    std::uint64_t lines = 0;
    std::uint64_t words = 0;
    std::uint64_t bytes = 0;
    bool operator==(const TextCounts&) const = default;
};
TextCounts count_file(const std::filesystem::path& path);

// Exercise 4a. Where to store the result for `input`: the same directory and
// stem, with the extension ".count".
std::filesystem::path count_sidecar(const std::filesystem::path& input);

// Exercise 4b. All regular files with extension ".txt" in `root` and its
// subdirectories, sorted.
std::vector<std::filesystem::path> text_files(const std::filesystem::path& root);

// Exercise 5a. UTC time as "2026/12/30 18:30:05".
std::string journal_stamp(std::chrono::sys_seconds when);

// Exercise 5b. Appends the line "<stamp> <message>\n" to `file`, creating it if
// needed and keeping what is there. Throws FileError if that fails.
void append_journal(const std::filesystem::path& file, std::string_view message,
                    std::chrono::sys_seconds when);

// Exercise 6. The whole program. For each file, in order, write to `out` the
// chosen counts (always in the order lines, words, bytes) and then the file name
// as given, separated by single spaces, one file per line.
// A file that cannot be read, or is larger than --max-bytes, gets a message on
// `err` that contains its name, and the other files are still processed.
// Returns 0 if all went well, 1 if any file failed, and 2 for a bad command line
// (message on `err`, nothing on `out`).
int run_tally(const std::vector<std::string_view>& args, std::ostream& out, std::ostream& err);
