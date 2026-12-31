#include "exercises.hpp"

#include <catch2/catch_test_macros.hpp>

#include <cstdlib>
#include <fstream>
#include <iterator>
#include <sstream>

namespace fs = std::filesystem;
using Args = std::vector<std::string_view>;

namespace {

// A fresh directory that disappears with the object.
class TempDir {
public:
    TempDir() {
        std::string pattern = (fs::temp_directory_path() / "lesson03-XXXXXX").string();
        if (mkdtemp(pattern.data()) == nullptr) {
            throw std::runtime_error("mkdtemp failed");
        }
        path_ = pattern;
    }
    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;
    ~TempDir() {
        std::error_code ignored;
        fs::remove_all(path_, ignored);
    }
    fs::path operator/(const std::string& name) const { return path_ / name; }
    const fs::path& path() const { return path_; }

    fs::path file(const std::string& name, std::string_view content) const {
        const fs::path full = path_ / name;
        fs::create_directories(full.parent_path());
        std::ofstream(full, std::ios::binary) << content;
        return full;
    }

private:
    fs::path path_;
};

std::string slurp(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

std::string usage_message(const Args& args) {
    try {
        parse_tally_args(args);
    } catch (const UsageError& error) {
        return error.what();
    }
    return "no UsageError";
}

}  // namespace

TEST_CASE("exercise 1: flags, values and files", "[ex1]") {
    const TallyOptions plain = parse_tally_args({"a.txt", "b.txt"});
    CHECK(plain.lines);
    CHECK(plain.words);
    CHECK(plain.bytes);
    CHECK_FALSE(plain.max_bytes.has_value());
    CHECK(plain.files == std::vector<std::string>{"a.txt", "b.txt"});

    const TallyOptions some = parse_tally_args({"--words", "x", "--max-bytes", "4096", "--lines"});
    CHECK(some.lines);
    CHECK(some.words);
    CHECK_FALSE(some.bytes);
    CHECK(some.max_bytes == 4096U);
    CHECK(some.files == std::vector<std::string>{"x"});

    const TallyOptions big = parse_tally_args({"--max-bytes", "18446744073709551615", "x"});
    CHECK(big.max_bytes == 18446744073709551615ULL);

    const TallyOptions after = parse_tally_args({"--bytes", "--", "--lines", "--"});
    CHECK_FALSE(after.lines);
    CHECK(after.files == std::vector<std::string>{"--lines", "--"});
}

TEST_CASE("exercise 1: bad command lines name the culprit", "[ex1]") {
    CHECK(usage_message({"--colour", "a"}).find("--colour") != std::string::npos);
    CHECK(usage_message({"a", "--max-bytes"}).find("--max-bytes") != std::string::npos);
    for (const std::string_view value : {"-1", "+1", "12k", "1.5", "", "18446744073709551616"}) {
        INFO("value: '" << value << "'");
        CHECK(usage_message({"--max-bytes", value, "a"}).find("--max-bytes") != std::string::npos);
    }
    CHECK(usage_message({"--lines", "a", "--lines"}).find("--lines") != std::string::npos);
    CHECK_THROWS_AS(parse_tally_args({"--max-bytes", "1", "--max-bytes", "2", "a"}), UsageError);
    CHECK_THROWS_AS(parse_tally_args({}), UsageError);
    CHECK_THROWS_AS(parse_tally_args({"--lines"}), UsageError);
}

TEST_CASE("exercise 2: flag beats environment beats fallback", "[ex2]") {
    const char* name = "LESSON03_SETTING";
    REQUIRE(unsetenv(name) == 0);
    CHECK(pick_setting(std::nullopt, name, "fallback") == "fallback");
    CHECK(pick_setting("flag", name, "fallback") == "flag");

    REQUIRE(setenv(name, "from env", 1) == 0);
    CHECK(pick_setting(std::nullopt, name, "fallback") == "from env");
    CHECK(pick_setting("flag", name, "fallback") == "flag");
    CHECK(pick_setting("", name, "fallback") == "");

    REQUIRE(setenv(name, "", 1) == 0);
    CHECK(pick_setting(std::nullopt, name, "fallback") == "fallback");
}

TEST_CASE("exercise 3: count_file counts exact bytes", "[ex3]") {
    const TempDir dir;
    CHECK(count_file(dir.file("a", "one two\nthree\n")) == TextCounts{2, 3, 14});
    CHECK(count_file(dir.file("empty", "")) == TextCounts{0, 0, 0});
    CHECK(count_file(dir.file("no-newline", "  x\t\ty  ")) == TextCounts{0, 2, 8});
    const std::string binary("a\0b\r\n\xff z", 8);
    CHECK(count_file(dir.file("binary", binary)) == TextCounts{1, 3, 8});
}

TEST_CASE("exercise 3: count_file reports what it cannot read", "[ex3]") {
    const TempDir dir;
    for (const fs::path& bad : {dir / "nope.txt", dir.path()}) {
        std::string message = "no FileError";
        try {
            count_file(bad);
        } catch (const FileError& error) {
            message = error.what();
        }
        INFO(message);
        CHECK(message.find(bad.string()) != std::string::npos);
    }
}

TEST_CASE("exercise 4a: count_sidecar keeps the directory and stem", "[ex4]") {
    CHECK(count_sidecar("notes/day.txt") == fs::path("notes/day.count"));
    CHECK(count_sidecar("plain") == fs::path("plain.count"));
    CHECK(count_sidecar("/var/x.tar.gz") == fs::path("/var/x.tar.count"));
    CHECK(count_sidecar("dir.d/readme") == fs::path("dir.d/readme.count"));
}

TEST_CASE("exercise 4b: text_files searches the whole tree in order", "[ex4]") {
    const TempDir dir;
    for (const char* name : {"b.txt", "a.txt", "sub/deeper/c.txt", "sub/d.md", "e.txt.bak"}) {
        dir.file(name, "x");
    }
    fs::create_directories(dir / "trap.txt");
    CHECK(text_files(dir.path()) ==
          std::vector<fs::path>{dir / "a.txt", dir / "b.txt", dir / "sub/deeper/c.txt"});
}

TEST_CASE("exercise 5a: journal_stamp formats UTC", "[ex5]") {
    using namespace std::chrono;
    const sys_seconds when = sys_days{year{2026} / December / 30} + hours{18} + minutes{30} +
                             seconds{5};
    CHECK(journal_stamp(when) == "2026/12/30 18:30:05");
    CHECK(journal_stamp(sys_seconds{}) == "1970/01/01 00:00:00");
}

TEST_CASE("exercise 5b: append_journal adds lines and reports failure", "[ex5]") {
    using namespace std::chrono;
    const TempDir dir;
    const fs::path log = dir / "journal.log";
    append_journal(log, "started", sys_seconds{seconds{0}});
    append_journal(log, "stopped", sys_seconds{seconds{61}});
    CHECK(slurp(log) == "1970/01/01 00:00:00 started\n1970/01/01 00:01:01 stopped\n");

    const fs::path impossible = dir / "no-such-directory/journal.log";
    std::string message = "no FileError";
    try {
        append_journal(impossible, "lost", sys_seconds{});
    } catch (const FileError& error) {
        message = error.what();
    }
    CHECK(message.find(impossible.string()) != std::string::npos);
    CHECK_THROWS_AS(append_journal("/dev/full", "no space", sys_seconds{}), FileError);
}

TEST_CASE("exercise 6: tally prints the chosen columns", "[ex6]") {
    const TempDir dir;
    const std::string a = dir.file("a.txt", "one two\nthree\n").string();
    const std::string b = dir.file("b.txt", "x\n").string();
    std::ostringstream out;
    std::ostringstream err;

    CHECK(run_tally({a, b}, out, err) == 0);
    CHECK(out.str() == "2 3 14 " + a + "\n1 1 2 " + b + "\n");
    CHECK(err.str().empty());

    out.str("");
    CHECK(run_tally({"--bytes", "--lines", a}, out, err) == 0);
    CHECK(out.str() == "2 14 " + a + "\n");
}

TEST_CASE("exercise 6: tally separates failures from results", "[ex6]") {
    const TempDir dir;
    const std::string small = dir.file("small.txt", "x\n").string();
    const std::string large = dir.file("large.txt", "0123456789\n").string();
    const std::string missing = (dir / "missing.txt").string();
    std::ostringstream out;
    std::ostringstream err;

    CHECK(run_tally({"--max-bytes", "5", "--words", missing, large, small}, out, err) == 1);
    CHECK(out.str() == "1 " + small + "\n");
    CHECK(err.str().find(missing) != std::string::npos);
    CHECK(err.str().find(large) != std::string::npos);

    std::ostringstream no_out;
    std::ostringstream usage;
    CHECK(run_tally({"--nonsense", small}, no_out, usage) == 2);
    CHECK(no_out.str().empty());
    CHECK(usage.str().find("--nonsense") != std::string::npos);
}
