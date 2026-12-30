#include <quantity/io.hpp>

#include <array>
#include <cstddef>
#include <string>

namespace quantity::detail {

namespace {

/// Display order of the SI base units in a canonical unit expression:
/// kg, m, s, A, K, mol, cd. The index selects from the exponent array order
/// {L, M, T, I, Th, N, J} used by `dimension_exponents()`.
struct BaseUnit {
    std::size_t exponent_index;
    const char* symbol;
};

constexpr std::array<BaseUnit, 7> kDisplayOrder = {{
    {1, "kg"},
    {0, "m"},
    {2, "s"},
    {3, "A"},
    {4, "K"},
    {5, "mol"},
    {6, "cd"},
}};

void append_factor(std::string& out, const BaseUnit& base, int exponent) {
    out += base.symbol;
    if (exponent != 1) {
        out += '^';
        out += std::to_string(exponent);
    }
}

}  // namespace

std::string unit_expression(const std::array<int, 7>& exponents) {
    std::string numerator;
    for (const BaseUnit& base : kDisplayOrder) {
        const int exponent = exponents[base.exponent_index];
        if (exponent > 0) {
            if (!numerator.empty()) {
                numerator += '*';
            }
            append_factor(numerator, base, exponent);
        }
    }

    if (!numerator.empty()) {
        // Positive part, then each negative factor as its own division so the
        // result is left-associative and re-parseable: kg/m/s^2 == kg/(m*s^2).
        std::string result = numerator;
        for (const BaseUnit& base : kDisplayOrder) {
            const int exponent = exponents[base.exponent_index];
            if (exponent < 0) {
                result += '/';
                append_factor(result, base, -exponent);
            }
        }
        return result;
    }

    // No positive exponent: write the negative ones with signed exponents,
    // e.g. "s^-1" or "kg^-1*m^-1".
    std::string inverse;
    for (const BaseUnit& base : kDisplayOrder) {
        const int exponent = exponents[base.exponent_index];
        if (exponent < 0) {
            if (!inverse.empty()) {
                inverse += '*';
            }
            append_factor(inverse, base, exponent);
        }
    }
    return inverse;
}

}  // namespace quantity::detail
