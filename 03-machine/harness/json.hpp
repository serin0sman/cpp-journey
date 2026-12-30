#pragma once

// Minimal, dependency-free JSON reader/writer for the Level 3 scaffold.
// It covers the subset used by harness/thresholds.json and by the benchmark's
// JSON report: objects, arrays, strings, numbers, booleans and null.
//
// This is deliberately small so the scaffold builds offline with no external
// dependency. Malformed input throws JsonError with a source:line:column prefix.

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace minigemm::scaffold {

class JsonError : public std::runtime_error {
 public:
  explicit JsonError(const std::string& message) : std::runtime_error(message) {}
};

struct JsonValue {
  enum class Kind { null_value, boolean, number, string, array, object };

  Kind kind = Kind::null_value;
  bool boolean = false;
  double number = 0.0;
  std::string string;
  std::vector<JsonValue> array;
  std::map<std::string, JsonValue> object;

  static JsonValue from_bool(bool value) {
    JsonValue out;
    out.kind = Kind::boolean;
    out.boolean = value;
    return out;
  }
  static JsonValue from_number(double value) {
    JsonValue out;
    out.kind = Kind::number;
    out.number = value;
    return out;
  }
  static JsonValue from_string(std::string value) {
    JsonValue out;
    out.kind = Kind::string;
    out.string = std::move(value);
    return out;
  }
  static JsonValue from_array() {
    JsonValue out;
    out.kind = Kind::array;
    return out;
  }
  static JsonValue from_object() {
    JsonValue out;
    out.kind = Kind::object;
    return out;
  }

  bool is_null() const noexcept { return kind == Kind::null_value; }
  bool is_bool() const noexcept { return kind == Kind::boolean; }
  bool is_number() const noexcept { return kind == Kind::number; }
  bool is_string() const noexcept { return kind == Kind::string; }
  bool is_array() const noexcept { return kind == Kind::array; }
  bool is_object() const noexcept { return kind == Kind::object; }

  const JsonValue* find(std::string_view key) const {
    if (kind != Kind::object) return nullptr;
    const auto it = object.find(std::string(key));
    return it == object.end() ? nullptr : &it->second;
  }
};

namespace json_detail {

inline void append_utf8(std::string& out, unsigned int code_point) {
  if (code_point <= 0x7FU) {
    out.push_back(static_cast<char>(code_point));
  } else if (code_point <= 0x7FFU) {
    out.push_back(static_cast<char>(0xC0U | (code_point >> 6U)));
    out.push_back(static_cast<char>(0x80U | (code_point & 0x3FU)));
  } else if (code_point <= 0xFFFFU) {
    out.push_back(static_cast<char>(0xE0U | (code_point >> 12U)));
    out.push_back(static_cast<char>(0x80U | ((code_point >> 6U) & 0x3FU)));
    out.push_back(static_cast<char>(0x80U | (code_point & 0x3FU)));
  } else {
    out.push_back(static_cast<char>(0xF0U | (code_point >> 18U)));
    out.push_back(static_cast<char>(0x80U | ((code_point >> 12U) & 0x3FU)));
    out.push_back(static_cast<char>(0x80U | ((code_point >> 6U) & 0x3FU)));
    out.push_back(static_cast<char>(0x80U | (code_point & 0x3FU)));
  }
}

class JsonParser {
 public:
  JsonParser(std::string_view text, std::string_view source) : text_(text), source_(source) {}

  JsonValue parse() {
    skip_whitespace();
    JsonValue value = parse_value(0);
    skip_whitespace();
    if (position_ != text_.size()) fail("unexpected trailing characters after the top-level value");
    return value;
  }

 private:
  [[noreturn]] void fail(const std::string& what) const {
    std::size_t line = 1;
    std::size_t column = 1;
    for (std::size_t index = 0; index < position_ && index < text_.size(); ++index) {
      if (text_[index] == '\n') {
        ++line;
        column = 1;
      } else {
        ++column;
      }
    }
    throw JsonError(std::string(source_) + ":" + std::to_string(line) + ":" + std::to_string(column) + ": " + what);
  }

  char peek() const { return position_ < text_.size() ? text_[position_] : '\0'; }

  void skip_whitespace() {
    while (position_ < text_.size()) {
      const char ch = text_[position_];
      if (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r') {
        ++position_;
      } else {
        break;
      }
    }
  }

  void expect_literal(std::string_view literal) {
    if (text_.substr(position_, literal.size()) != literal) fail("invalid literal");
    position_ += literal.size();
  }

  unsigned int parse_hex4() {
    unsigned int value = 0;
    for (int digit = 0; digit < 4; ++digit) {
      const char ch = peek();
      unsigned int nibble = 0;
      if (ch >= '0' && ch <= '9') {
        nibble = static_cast<unsigned int>(ch - '0');
      } else if (ch >= 'a' && ch <= 'f') {
        nibble = static_cast<unsigned int>(ch - 'a') + 10U;
      } else if (ch >= 'A' && ch <= 'F') {
        nibble = static_cast<unsigned int>(ch - 'A') + 10U;
      } else {
        fail("invalid \\u escape in string");
      }
      value = (value << 4U) | nibble;
      ++position_;
    }
    return value;
  }

  std::string parse_string() {
    if (peek() != '"') fail("expected a string");
    ++position_;
    std::string out;
    while (true) {
      if (position_ >= text_.size()) fail("unterminated string");
      const unsigned char ch = static_cast<unsigned char>(text_[position_]);
      if (ch == '"') {
        ++position_;
        return out;
      }
      if (ch == '\\') {
        ++position_;
        if (position_ >= text_.size()) fail("unterminated escape sequence");
        const char escape = text_[position_++];
        switch (escape) {
          case '"': out.push_back('"'); break;
          case '\\': out.push_back('\\'); break;
          case '/': out.push_back('/'); break;
          case 'b': out.push_back('\b'); break;
          case 'f': out.push_back('\f'); break;
          case 'n': out.push_back('\n'); break;
          case 'r': out.push_back('\r'); break;
          case 't': out.push_back('\t'); break;
          case 'u': {
            unsigned int code_point = parse_hex4();
            if (code_point >= 0xD800U && code_point <= 0xDBFFU) {
              if (position_ + 1 >= text_.size() || text_[position_] != '\\' || text_[position_ + 1] != 'u') {
                fail("unpaired high surrogate in string");
              }
              position_ += 2;
              const unsigned int low = parse_hex4();
              if (low < 0xDC00U || low > 0xDFFFU) fail("invalid low surrogate in string");
              code_point = 0x10000U + ((code_point - 0xD800U) << 10U) + (low - 0xDC00U);
            } else if (code_point >= 0xDC00U && code_point <= 0xDFFFU) {
              fail("unpaired low surrogate in string");
            }
            append_utf8(out, code_point);
            break;
          }
          default: fail("invalid escape sequence in string");
        }
      } else if (ch < 0x20U) {
        fail("unescaped control character in string");
      } else {
        out.push_back(static_cast<char>(ch));
        ++position_;
      }
    }
  }

  JsonValue parse_number() {
    const std::size_t start = position_;
    if (peek() == '-') ++position_;
    if (peek() == '0') {
      ++position_;
    } else if (peek() >= '1' && peek() <= '9') {
      while (peek() >= '0' && peek() <= '9') ++position_;
    } else {
      fail("invalid number");
    }
    if (peek() == '.') {
      ++position_;
      if (!(peek() >= '0' && peek() <= '9')) fail("expected digits after decimal point");
      while (peek() >= '0' && peek() <= '9') ++position_;
    }
    if (peek() == 'e' || peek() == 'E') {
      ++position_;
      if (peek() == '+' || peek() == '-') ++position_;
      if (!(peek() >= '0' && peek() <= '9')) fail("expected digits in exponent");
      while (peek() >= '0' && peek() <= '9') ++position_;
    }
    const std::string token(text_.substr(start, position_ - start));
    char* end = nullptr;
    const double value = std::strtod(token.c_str(), &end);
    if (end != token.c_str() + token.size() || !std::isfinite(value)) fail("number out of range");
    JsonValue out;
    out.kind = JsonValue::Kind::number;
    out.number = value;
    return out;
  }

  JsonValue parse_object(int depth) {
    ++position_;  // consume '{'
    JsonValue out = JsonValue::from_object();
    skip_whitespace();
    if (peek() == '}') {
      ++position_;
      return out;
    }
    while (true) {
      skip_whitespace();
      if (peek() != '"') fail("expected a string key in object");
      std::string key = parse_string();
      skip_whitespace();
      if (peek() != ':') fail("expected ':' after object key");
      ++position_;
      skip_whitespace();
      JsonValue value = parse_value(depth + 1);
      if (out.object.find(key) != out.object.end()) fail("duplicate object key '" + key + "'");
      out.object.emplace(std::move(key), std::move(value));
      skip_whitespace();
      if (peek() == ',') {
        ++position_;
        continue;
      }
      if (peek() == '}') {
        ++position_;
        return out;
      }
      fail("expected ',' or '}' in object");
    }
  }

  JsonValue parse_array(int depth) {
    ++position_;  // consume '['
    JsonValue out = JsonValue::from_array();
    skip_whitespace();
    if (peek() == ']') {
      ++position_;
      return out;
    }
    while (true) {
      skip_whitespace();
      out.array.push_back(parse_value(depth + 1));
      skip_whitespace();
      if (peek() == ',') {
        ++position_;
        continue;
      }
      if (peek() == ']') {
        ++position_;
        return out;
      }
      fail("expected ',' or ']' in array");
    }
  }

  JsonValue parse_value(int depth) {
    if (depth > 64) fail("JSON nesting too deep");
    skip_whitespace();
    switch (peek()) {
      case '{': return parse_object(depth);
      case '[': return parse_array(depth);
      case '"': {
        JsonValue out;
        out.kind = JsonValue::Kind::string;
        out.string = parse_string();
        return out;
      }
      case 't': {
        expect_literal("true");
        return JsonValue::from_bool(true);
      }
      case 'f': {
        expect_literal("false");
        return JsonValue::from_bool(false);
      }
      case 'n': {
        expect_literal("null");
        return JsonValue{};
      }
      default: return parse_number();
    }
  }

  std::string_view text_;
  std::string_view source_;
  std::size_t position_ = 0;
};

inline void write_escaped_string(std::string& out, std::string_view text) {
  out.push_back('"');
  for (const char ch : text) {
    switch (ch) {
      case '"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\b': out += "\\b"; break;
      case '\f': out += "\\f"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default: {
        const unsigned char byte = static_cast<unsigned char>(ch);
        if (byte < 0x20U) {
          char buffer[8];
          std::snprintf(buffer, sizeof(buffer), "\\u%04x", static_cast<unsigned int>(byte));
          out += buffer;
        } else {
          out.push_back(ch);
        }
      }
    }
  }
  out.push_back('"');
}

inline void write_indent(std::string& out, int indent, int depth) {
  if (indent > 0) out.append(static_cast<std::size_t>(indent) * static_cast<std::size_t>(depth), ' ');
}

inline void write_json(std::string& out, const JsonValue& value, int indent, int depth) {
  switch (value.kind) {
    case JsonValue::Kind::null_value: out += "null"; return;
    case JsonValue::Kind::boolean: out += value.boolean ? "true" : "false"; return;
    case JsonValue::Kind::number: {
      if (!std::isfinite(value.number)) {
        out += "null";
        return;
      }
      std::ostringstream stream;
      stream << std::setprecision(17) << value.number;
      out += stream.str();
      return;
    }
    case JsonValue::Kind::string: write_escaped_string(out, value.string); return;
    case JsonValue::Kind::array: {
      if (value.array.empty()) {
        out += "[]";
        return;
      }
      out += "[\n";
      for (std::size_t index = 0; index < value.array.size(); ++index) {
        write_indent(out, indent, depth + 1);
        write_json(out, value.array[index], indent, depth + 1);
        if (index + 1 < value.array.size()) out.push_back(',');
        out.push_back('\n');
      }
      write_indent(out, indent, depth);
      out.push_back(']');
      return;
    }
    case JsonValue::Kind::object: {
      if (value.object.empty()) {
        out += "{}";
        return;
      }
      out += "{\n";
      std::size_t index = 0;
      for (const auto& [key, member] : value.object) {
        write_indent(out, indent, depth + 1);
        write_escaped_string(out, key);
        out += ": ";
        write_json(out, member, indent, depth + 1);
        if (++index < value.object.size()) out.push_back(',');
        out.push_back('\n');
      }
      write_indent(out, indent, depth);
      out.push_back('}');
      return;
    }
  }
}

}  // namespace json_detail

inline JsonValue parse_json(std::string_view text, std::string_view source = "<json>") {
  return json_detail::JsonParser(text, source).parse();
}

inline std::string to_json(const JsonValue& value, int indent = 2) {
  std::string out;
  json_detail::write_json(out, value, indent, 0);
  return out;
}

}  // namespace minigemm::scaffold
