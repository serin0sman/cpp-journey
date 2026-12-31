#include "exercises.hpp"

// YOUR TASK: (exercise 1)
TallyOptions parse_tally_args([[maybe_unused]] const std::vector<std::string_view>& args) {
    throw std::logic_error("TODO: parse_tally_args");
}

// YOUR TASK: (exercise 2)
std::string pick_setting([[maybe_unused]] const std::optional<std::string>& flag,
                         [[maybe_unused]] const std::string& env_name,
                         [[maybe_unused]] const std::string& fallback) {
    throw std::logic_error("TODO: pick_setting");
}

// YOUR TASK: (exercise 3)
TextCounts count_file([[maybe_unused]] const std::filesystem::path& path) {
    throw std::logic_error("TODO: count_file");
}

// YOUR TASK: (exercise 4a)
std::filesystem::path count_sidecar([[maybe_unused]] const std::filesystem::path& input) {
    throw std::logic_error("TODO: count_sidecar");
}

// YOUR TASK: (exercise 4b)
std::vector<std::filesystem::path> text_files(
    [[maybe_unused]] const std::filesystem::path& root) {
    throw std::logic_error("TODO: text_files");
}

// YOUR TASK: (exercise 5a)
std::string journal_stamp([[maybe_unused]] std::chrono::sys_seconds when) {
    throw std::logic_error("TODO: journal_stamp");
}

// YOUR TASK: (exercise 5b)
void append_journal([[maybe_unused]] const std::filesystem::path& file,
                    [[maybe_unused]] std::string_view message,
                    [[maybe_unused]] std::chrono::sys_seconds when) {
    throw std::logic_error("TODO: append_journal");
}

// YOUR TASK: (exercise 6)
int run_tally([[maybe_unused]] const std::vector<std::string_view>& args,
              [[maybe_unused]] std::ostream& out, [[maybe_unused]] std::ostream& err) {
    throw std::logic_error("TODO: run_tally");
}
