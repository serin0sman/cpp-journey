#pragma once
// Lesson 04 (module 02): recursive parsing, on a tiny Lisp-like language.
//
//   expr    := list | text | atom
//   list    := '(' expr* ')'
//   text    := '"' characters '"'      a doubled quote "" stands for one quote
//   atom    := one or more characters that are not whitespace ( ) " ;
//              it is an integer if it is  -?digits,  otherwise a symbol
//   comment := ';' up to the end of the line (allowed wherever whitespace is)

#include <cstddef>
#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

struct Symbol {
    std::string name;
    bool operator==(const Symbol&) const = default;
};

// A tree: a list holds more nodes.
struct Node {
    std::variant<long, Symbol, std::string, std::vector<Node>> value;
    bool operator==(const Node&) const = default;
};
using List = std::vector<Node>;

// Exercise 1. One of "bool:true", "int:42", "real:2.5", "text:hi".
using Scalar = std::variant<bool, long, double, std::string>;
std::string describe(const Scalar& value);

// Exercise 2. Source form: integers and symbols as they are, text in quotes with
// inner quotes doubled, lists as "(a b c)" with single spaces.
std::string to_text(const Node& node);

// Exercises 3 to 5 are all `read`.
enum class ReadErrorKind {
    unexpected_end,       // at the end of the input
    unexpected_close,     // at the stray ')'
    trailing_input,       // at the first character of the extra
    number_out_of_range,  // at the first character of the number
    too_deep              // at the '(' that exceeds kMaxDepth
};

class ReadError : public std::runtime_error {
public:
    ReadError(ReadErrorKind kind, std::size_t line, std::size_t column)
        : std::runtime_error(std::to_string(line) + ":" + std::to_string(column) + ": read error"),
          kind_(kind), line_(line), column_(column) {}
    ReadErrorKind kind() const noexcept { return kind_; }
    std::size_t line() const noexcept { return line_; }      // from 1
    std::size_t column() const noexcept { return column_; }  // from 1, in bytes

private:
    ReadErrorKind kind_;
    std::size_t line_;
    std::size_t column_;
};

inline constexpr std::size_t kMaxDepth = 64;  // lists nested inside lists

// Exactly one expression, with optional whitespace and comments around it.
Node read(std::string_view text);

// Exercise 6. An integer is its own value. A non-empty list whose head is a
// symbol naming an operator applies it to the values of the other elements.
// Everything else throws EvalError.
class EvalError : public std::runtime_error {
    using std::runtime_error::runtime_error;
};
using Operator = std::function<long(const std::vector<long>&)>;
using Operators = std::map<std::string, Operator, std::less<>>;
long evaluate(const Node& node, const Operators& operators);
