# Design decisions — `quantity`

Fill this in as you go. For each decision: what you chose, what you rejected, and why. This
is the part a grade or an interviewer really probes — and it is where the scaffold's "yours"
items become defensible choices rather than copied code.

Keep it short and specific. Bullet points are fine; a sentence per decision with the
alternative you rejected is better than an essay.

## Scope and constraints

- **What did you add beyond the starter?** Extra units or literals? Extra dimensions? More
  tests? Why were they needed, and what did you leave out on purpose?
- **What is the smallest coherent public API here, and which `detail::` helpers stay
  internal?** Where is the line between "product" and implementation in your headers?
- **What would you cut first if the scope doubled?** (This forces a priority order.)

## Dimension algebra

- **Representation:** one exponent per base dimension, carried in named wrapper types
  (`LengthExp<1>`, `TimeExp<-1>`, ...). Why named wrappers instead of a bare
  `std::array<int, 7>` or seven plain `int` template parameters? What do you lose?
- **Canonical form:** why is `std::is_same_v` the right equality check for dimensions? What
  invariant must every helper preserve, and how do the compile-time `static_assert`s in
  `dimensions.hpp` guard it?
- **Integer powers:** how do `pow<0>`, `pow<-1>` and `pow<2>` behave for the exponent and for
  the value? Why is a fractional power out of scope, and what would adding one cost?
- **Derived dimensions:** which aliases did you use, and which did you add? Why keep derived
  dimensions as aliases rather than distinct types?
- **Scale factors:** why do units carry `std::ratio` while dimensions carry only exponents?
  What would "dimension carries the scale" change in `Quantity`'s type?

## Units and literals

- **Unit set:** why these 24 units, and why the non-SI time units (`min`, `h`, `d`, `yr`)?
  Which common units did you deliberately leave out (e.g. `Mpc`, `L`, `bar`), and how does the
  consumer example cope without them?
- **Ratio vs. floating point:** what does `std::ratio` buy you, and where does it hurt?
  (`Year::ratio::num` is 31557600; a megaparsec ratio would overflow `std::intmax_t` — what
  does that say about where scale factors belong?)
- **Literals:** why `long double` parameters returning `double` quantities? Why are integer
  literals (`1_m`) not provided? What does the `_m.in<Meter>()` lexing trap teach about the
  literal grammar?
- **Catalog:** why keep `kUnitCatalog` in sync with the unit tags? What would happen if a
  literal existed without a catalog entry, or vice versa? Is there a way to make that drift a
  compile-time error?

## Quantity type and value semantics

- **Canonical SI storage:** `Quantity<Dim, Rep>` stores one value in SI base units. What do
  you gain (no unit in the type, no scaling during arithmetic, trivial layout), and what do
  you lose (no display unit; `to_string` cannot print `1 km`)?
- **Conversions are explicit:** why are `from<Unit>` / `in<Unit>` member functions rather than
  implicit converting constructors? How does the `explicit` representation constructor enforce
  "no implicit lossy conversion"? What about widening (`int` quantity → `double` quantity) —
  should that be implicit, and what would the tests need to change?
- **Value semantics:** why is `Quantity` trivially copyable and standard-layout? What does
  Rule of Zero give you here? Which tests pin `sizeof` / trivial copyability down?
- **Zero cost:** how would you convince a skeptic that `a + b` on quantities compiles to the
  same instructions as `a + b` on doubles? What did you check (`sizeof`, assembly, a
  benchmark)? What did you not check?

## Constraints and diagnostics

- **Strategy:** `static_assert` in the function body vs. a constrained overload vs. a deleted
  overload vs. a CPO — which did you choose for `+`, `-`, comparison, `from`/`in`, and why?
  What did each choice do to the diagnostic and to overload resolution?
- **Message quality:** what does the compiler trace show when `1.0_m + 2.0_s` fails? Where do
  `Length` and `Time` come from? Is the message understandable without knowing the
  implementation?
- **`operator<=>`:** why one three-way comparison instead of five relational operators? Which
  operators does C++20 derive from it, and why does `==` still need its own overload? What
  ordering category is right for `double`, and what happens with NaN?
- **`cases.json`:** did you keep the scaffold's expected wording, or change it? If you changed
  it, what did that change about the diagnostic? (Record any edit.)
- **Limits:** what incompatible operation is still not rejected (e.g. `Quantity<Length, int>`
  vs `Quantity<Length, unsigned>`), and would you add a constraint for it?

## Error policy and parser

- **Policy:** the scaffold fixes parsing to exceptions (`ParseError`). Why might a caller
  prefer a result type (`std::expected`-style) instead? What would change in the tests? Where
  does each policy put the cost?
- **`ParseError`:** why carry `kind()`, `position()` and `what()`? Which error would be hard to
  act on with only a message? Is `position()` byte-based or character-based, and does that
  matter for UTF-8 input?
- **Grammar decisions:** how do whitespace, implicit multiplication, `*`/`/` precedence and
  left-associativity work? Why is `kg/m/s^2` read as `(kg/m)/s^2`? What would a
  denominator-product grammar (`m/(s*s)`) change, and why would `to_string` need parentheses
  then?
- **Token rules:** why is `ms` one symbol but `m s` two? How are `^`, signed exponents and
  invalid exponents handled? Where is `position()` defined for each kind?
- **Numbers:** how do you scan and validate a number, and how do you reject overflow to
  infinity? What locales or representations could bite you?
- **Dimension check:** why does `parse_quantity<Dim>` own the mismatch check rather than
  `parse_text`? What would `parse_text` need to know to do it instead?
- **Scaling:** how is `ratio^exponent` accumulated (per factor vs. once)? What numerical error
  does it introduce, and how does the tolerance in the tests relate to it?
- **Extensions:** what would it take to add parentheses, fractional powers, or a `1/s` leading
  denominator? Which error kinds would be new?

## Formatting

- **Canonical output:** why print SI base units in the order kg, m, s, A, K, mol, cd rather
  than derived names (`N`, `J`, `Pa`) or the unit the user wrote? What does `to_string(1.0_km)`
  print, and why?
- **Expression style:** why `kg*m/s^2` and `kg/m/s^2` instead of `kg/(m*s^2)` or
  `kg*m^-1*s^-2`? Which of those re-parse under your grammar?
- **Number formatting:** what does `std::ostringstream` default formatting give for `3.0`,
  `9.81`, `0.5`, `1e-18`? What would change with `std::setprecision`, `std::to_chars`, or
  `std::format`?
- **Round-trip:** how do you know `parse_quantity<Dim>(to_string(q))` agrees with `q`? What
  precision does the default formatting lose for a long double or a 17-digit double?

## Consumer example

- **Formula:** how did you represent `H0 = 70 km/s/Mpc` without a megaparsec unit? Is the
  numeric factor for Mpc in the right place dimensionally? What does `1.0 / h0` do to the
  dimension?
- **Output:** why print `H0` in `s^-1`, `t_H` in seconds and in Gyr? Which conversions are
  explicit, and where does the `1e9` live?
- **Packaging:** how does the consumer find the library (no include paths, no source tree)? If
  the consumer failed to link, what would you check first — the export set, the install
  include dir, or the target's link interface?

## Tests

- **Coverage:** what is your coverage method (`gcovr`, `llvm-cov`, `lcov`), what is your
  measured line coverage, and which lines are deliberately uncovered?
- **Additions:** which tests did you add beyond the scaffold, and what bug or gap motivated
  each? Which compile-fail case did you add, and what wording does it require?
- **Changes:** did you modify any provided test, tolerance, or `cases.json` entry? What and
  why? Remember: changing the spec is a design decision, not a way to get green.
- **`constexpr`:** did you make the operations and literals `constexpr`? Does the self-check in
  `test_quantity.cpp` compile? What stopped `to_string` (if anything) from being `constexpr`?

## Stretch / benchmarks (not scaffolded)

- If you did a zero-cost check: what did you compare, how did you stop the optimizer from
  deleting the work, and what did the assembly or numbers show? What would a fairer benchmark
  look like (Module 02's `benchlab` formalises this)?

## Known limitations and next steps

- What does the library not do that a real units library would (fractional powers, runtime
  dimensions, affine units like °C, user-defined units, display units, formatting,
  serialization)?
- Which of those would you do next, and what would it change in the type design?
