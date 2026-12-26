---
title: "Numeric Foundation: Fixed Design Decisions"
type: decision-spec
area: core
status: completed
date: 2026-12-17
part_of: [standalone-solver-roadmap.md]
verified_by: [skeleton.numeric]
---

# Numeric Foundation

This spec traverses node 5, Numeric foundation, of the [roadmap](./standalone-solver-roadmap.md), under the
[scope spec](./standalone-solver-scope-decisions.md), cited as "scope n". It builds the numeric primitives that later
nodes call, and the oracle data that proves each bit-identical to upstream on every supported platform (SSC.D70). It
fixes declarations (§1) and behaviour (§2), without function bodies. [Foundation](./foundation-decisions.md) is
"foundation n", the [oracle spec](./oracle-decisions.md) "oracle n", and `DIFF-nn` a row of the
[retirement spec](./reference-retirement-decisions.md) or [register](./difference-register.md). Node 4's spec,
`headless-demo-decisions.md`, is "node 4 n".

Upstream's files are at `206b78d9c5604c3f42eea67ad9ea30da7d26be00`, under `packages/core/src/straight-skeleton`.
*(measured)* was run on 2026-12-17 as §5 records, *(inferred)* follows from reading or a standard and was not run,
and *(unmeasured)* was not tried.

## 1. Type Roster

```text
solver/src/                      number_semantics.{h,cpp}, hypotenuse.{h,cpp}, binary_exponent.{h,cpp}, stable_sort.h,
                                 bit_classification.h (amended by SSC.D297),
                                 geometry_roles.h, segment.h, ray.h, tolerance_constants.h, tolerances.{h,cpp},
                                 vector_math.{h,cpp}, ray_intersection.{h,cpp}, planar_geometry.{h,cpp},
                                 loop_crossing.{h,cpp}
solver/THIRD_PARTY_NOTICES.md    gains the hypot and point-in-polygon notices
tests/                           numeric_tests.cpp (add_numeric_tests in suites.h), probes/numeric_unity.cpp
tests/oracle/numeric/            index.txt, <primitive>/<group>.vectors
tools/oracle_reader/             gains the reader of tests/oracle/numeric (node 4 14)
tools/oracle/                    numeric_corpus.mjs, numeric_format.mjs
```

All of `solver/`'s C++ is in `skeleton_solver::detail`, laid out compactly here. A comment names the upstream site.
`vector2` and `perceptual_floor_length` are node 4's, from `vector2.h` and `floor_lengths.h` (SSC.D109), and
`strong_value` is node 1's: none is declared here.

```cpp
// number_semantics.h: JavaScript's meanings
[[nodiscard]] bool is_nan(double value);                         // Number.isNaN
[[nodiscard]] bool is_finite(double value);                      // Number.isFinite
[[nodiscard]] bool is_truthy(double value);                      // a number as a condition
[[nodiscard]] double minimum(double first, double second);       // Math.min(a, b)
[[nodiscard]] double maximum(double first, double second);       // Math.max(a, b)
[[nodiscard]] double minimum_of(std::span<double const> values); // Math.min(...values)
[[nodiscard]] double maximum_of(std::span<double const> values); // Math.max(...values)
// hypotenuse.h, binary_exponent.h: the owned maths
[[nodiscard]] double compute_hypotenuse(double first, double second);      // proven bounds: sqrt(x * x + y * y), asserted
[[nodiscard]] double compute_hypotenuse_slow(double first, double second); // Math.hypot(a, b) (amended by SSC.D297)
[[nodiscard]] int nearest_exponent(double side);                 // normalisation.ts: Math.round(Math.log2(side))
[[nodiscard]] double power_of_two(int exponent);                 // normalisation.ts: 2 ** exponent
// stable_sort.h: Array.prototype.sort and toSorted; precedes(a, b) is upstream's compare(a, b) < 0
template <typename Element, typename Precedes>
void sort_stably(std::span<Element> items, Precedes const& precedes);
// geometry_roles.h
using clockwise_basis = strong_value<struct clockwise_basis_tag, vector2>;
using widdershins_basis = strong_value<struct widdershins_basis_tag, vector2>;
using separation_basis = strong_value<struct separation_basis_tag, vector2>; // unit, along a separation
using bisector_basis = strong_value<struct bisector_basis_tag, vector2>;
using wall_basis = strong_value<struct wall_basis_tag, vector2>;
using separation_vector = strong_value<struct separation_vector_tag, vector2>;
using ray_source = strong_value<struct ray_source_tag, vector2>;
using ray_basis = strong_value<struct ray_basis_tag, vector2>;
using segment_start = strong_value<struct segment_start_tag, vector2>;
using segment_end = strong_value<struct segment_end_tag, vector2>;
using scale_factor = strong_value<struct scale_factor_tag, double>;
using ray_distance = strong_value<struct ray_distance_tag, double>;
using vector_length = strong_value<struct vector_length_tag, double>;
using perpendicular_distance = strong_value<struct perpendicular_distance_tag, double>;
using segment_length = strong_value<struct segment_length_tag, double>;
using perimeter_length = strong_value<struct perimeter_length_tag, double>;
using clockwise_weight = strong_value<struct clockwise_weight_tag, double>;
using widdershins_weight = strong_value<struct widdershins_weight_tag, double>;
using edge_weight = strong_value<struct edge_weight_tag, double>;
using weight_difference = strong_value<struct weight_difference_tag, double>;
using weighted_rate_term = strong_value<struct weighted_rate_term_tag, double>;
using numerator_triple_sum = strong_value<struct numerator_triple_sum_tag, double>;
using denominator_triple_sum = strong_value<struct denominator_triple_sum_tag, double>;
using cramer_quotient = strong_value<struct cramer_quotient_tag, double>;
using cramer_determinant = strong_value<struct cramer_determinant_tag, double>;
using sine_bar = strong_value<struct sine_bar_tag, double>;
using same_point_box = strong_value<struct same_point_box_tag, double>;
using coaxiality_floor_length = strong_value<struct coaxiality_floor_length_tag, double>;
using simultaneity_window_length = strong_value<struct simultaneity_window_length_tag, double>;
// segment.h, ray.h
struct segment { segment_start start; segment_end end; }; // an upstream (a, b) or (from, to)
struct ray { ray_source source; ray_basis basis; };       // types.ts RayProjection; makeRay is its brace
// tolerance_constants.h: literals, each named as in constants.ts unless it says otherwise
inline constexpr double double_epsilon = 0x1p-52;                        // Number.EPSILON
inline constexpr double unit_roundoff = 0x1p-53;
inline constexpr double square_root_of_two = 0x1.6a09e667f3bcdp+0;       // Math.SQRT2 (DIFF-50)
inline constexpr double smallest_normal_double = 0x1p-1022;              // normalisation.ts
inline constexpr double largest_finite_double = 0x1.fffffffffffffp+1023; // Number.MAX_VALUE
inline constexpr double positive_infinity = std::bit_cast<double>(std::uint64_t{0x7ff0000000000000}); // Infinity
inline constexpr double quiet_nan = std::bit_cast<double>(std::uint64_t{0x7ff8000000000000});         // decision 12
inline constexpr double cross_product_rounding_units = 2;
inline constexpr double determinant3_rounding_units = 5;
inline constexpr double arrival_moment_ulps = 64;
inline constexpr double flat_stretch_bar_floors = 4;
inline constexpr double unit_cross_product_rounding_bound = 0x1p-52;     // 2u
inline constexpr double offset_rate_forward_rounding_bound = 0x1p-50;    // 8u
inline constexpr double default_perceptual_floor = 1e-6;                 // canonicalisation.ts SKELETON_NOISE_FLOOR
inline constexpr double held_simultaneity_window = 1e-8;
inline constexpr same_point_box arithmetic_same_point_box{1e-8};
inline constexpr sine_bar point_on_ray_sine_bar{1e-8};
inline constexpr sine_bar zero_rate_sine_bar{1e-8};
```

```cpp
// tolerances.h: constants.ts, by the same names
using matrix3_row = std::array<double, 3>;
[[nodiscard]] sine_bar compute_angular_resolution(perceptual_floor_length floor);
[[nodiscard]] coaxiality_floor_length compute_coaxiality_floor(perceptual_floor_length floor);
[[nodiscard]] simultaneity_window_length compute_simultaneity_window(perceptual_floor_length floor);
[[nodiscard]] double compute_degenerate_area_bar(perceptual_floor_length floor, perimeter_length perimeter);
[[nodiscard]] double compute_max_weight_ratio(perceptual_floor_length floor);
[[nodiscard]] sine_bar compute_min_weight_turn_sine(perceptual_floor_length floor, weight_difference difference);
[[nodiscard]] double compute_basis_sum_rounding_bound(edge_weight first, edge_weight second);
[[nodiscard]] double compute_weighted_rate_sum_rounding_bound(weighted_rate_term first_term,
                                                              weighted_rate_term second_term, edge_weight first_weight,
                                                              edge_weight second_weight);
[[nodiscard]] double compute_determinant3_triple_sum(matrix3_row row0, matrix3_row row1, matrix3_row row2);
[[nodiscard]] double compute_determinant3_rounding_bound(double triple_sum);
[[nodiscard]] double compute_cramer_quotient_rounding_bound(numerator_triple_sum numerator,
                                                            denominator_triple_sum denominator,
                                                            cramer_quotient quotient, cramer_determinant determinant);
// vector_math.h: core-functions.ts
struct normalised_vector { vector2 direction; vector_length length; };
[[nodiscard]] vector2 add(vector2 first, vector2 second);                       // addVectors
[[nodiscard]] vector2 subtract(vector2 first, vector2 second);                  // subtractVectors: first - second
[[nodiscard]] vector2 scale(vector2 vector, scale_factor factor);               // scaleVector
[[nodiscard]] vector2 negate(vector2 vector);                                   // negateVector
[[nodiscard]] vector2 rotate_clockwise_90(vector2 vector);                      // rotateCw90: (y, -x)
[[nodiscard]] vector2 rotate_widdershins_90(vector2 vector);                    // rotateWs90: that, negated
[[nodiscard]] double cross(vector2 first, vector2 second);                      // a.x * b.y - b.x * a.y
[[nodiscard]] double dot(vector2 first, vector2 second);                        // a.x * b.x + a.y * b.y
[[nodiscard]] double size_of_vector(vector2 vector);                            // sqrt(x * x + y * y), no hypot
[[nodiscard]] normalised_vector normalise_vector(vector2 vector);               // normalize
[[nodiscard]] vector2 make_basis(segment between);                              // makeBasis
[[nodiscard]] vector2 make_weighted_bisected_basis(clockwise_basis clockwise, widdershins_basis negated_widdershins,
                                                   clockwise_weight clockwise_speed,
                                                   widdershins_weight widdershins_speed);
[[nodiscard]] vector2 position_along_ray(ray along, ray_distance distance);     // findPositionAlongRay
[[nodiscard]] bool are_same_point(vector2 first, vector2 second, same_point_box box); // vectorsAreEqual
[[nodiscard]] bool is_sine_below(vector2 first, vector2 second, sine_bar bar);
[[nodiscard]] bool are_directions_same(vector2 first, vector2 second, sine_bar bar);
[[nodiscard]] double project_to_perpendicular(separation_basis separation, wall_basis wall, vector_length length);
[[nodiscard]] double project_from_perpendicular(bisector_basis bisector, wall_basis wall,
                                                perpendicular_distance perpendicular);
[[nodiscard]] bool is_offset_rate_zero(double rate);                            // offsetRateIsArithmeticZero
// ray_intersection.h: intersection-edges.ts
enum class intersection_kind
{
    converging, head_on, parallel, diverging, identical_source, co_linear_from_1, co_linear_from_2,
};
using first_ray_distance = strong_value<struct first_ray_distance_tag, double>;
using second_ray_distance = strong_value<struct second_ray_distance_tag, double>;
struct ray_intersection { first_ray_distance first; second_ray_distance second; intersection_kind kind{}; };
[[nodiscard]] double compute_lateral_offset(separation_vector separation, ray_basis basis);
[[nodiscard]] double compute_symmetric_lateral_offset(separation_vector separation, ray_basis first, ray_basis second);
[[nodiscard]] ray_intersection intersect_rays(ray first, ray second, coaxiality_floor_length lane,
                                              sine_bar resolution);
// planar_geometry.h: planar-geometry.ts
using first_segment_parameter = strong_value<struct first_segment_parameter_tag, double>;
using second_segment_parameter = strong_value<struct second_segment_parameter_tag, double>;
struct segment_intersection { first_segment_parameter first; second_segment_parameter second; vector2 point; };
[[nodiscard]] std::size_t get_next_index(std::size_t index, ring_size count);   // ring.h, around a ring
[[nodiscard]] double compute_distance(vector2 from, vector2 to);                // compute_hypotenuse_slow of to - from (amended by SSC.D297)
[[nodiscard]] std::optional<segment_intersection> intersect_segments(segment first, segment second);
[[nodiscard]] double compute_signed_area(std::span<vector2 const> ring);
[[nodiscard]] perimeter_length compute_ring_perimeter(std::span<vector2 const> ring);
[[nodiscard]] bool is_clockwise(std::span<vector2 const> ring);
[[nodiscard]] bool is_point_in_polygon(vector2 point, std::span<vector2 const> ring);
[[nodiscard]] double compute_distance_to_supporting_line(vector2 point, segment line);
[[nodiscard]] double compute_distance_to_segment(vector2 point, segment target);
// loop_crossing.h: polygon-decomposition.ts
using first_edge_index = strong_value<struct first_edge_index_tag, int>;
using second_edge_index = strong_value<struct second_edge_index_tag, int>;
struct loop_crossing { first_edge_index first; second_edge_index second; };    // CrossingPoint's two edges.
// The self-contact check's unit renames it edge_pair, unchanged (SSC.D611, unbuilt).
[[nodiscard]] bool is_endpoint_touch(double parameter, segment_length length, perceptual_floor_length floor);
[[nodiscard]] std::optional<loop_crossing> find_first_crossing(std::span<vector2 const> ring,
                                                               perceptual_floor_length floor);
```

```cpp
// tools/oracle_reader, in namespace skeleton_solver_oracle: node 4 14's reader of this node's files,
// in numeric_names.h, numeric_index_entry.h and numeric_group.h; parse_token.h gains parse_integer
using primitive_name = strong_value<struct primitive_name_tag, std::string>;
using group_name = strong_value<struct group_name_tag, std::string>;
using input_tokens = strong_value<struct input_tokens_tag, std::vector<std::string>>;
using result_tokens = strong_value<struct result_tokens_tag, std::vector<std::string>>;
struct numeric_index_entry { primitive_name primitive; group_name group; int count{}; }; // a `file` line
struct numeric_vector { input_tokens inputs; result_tokens results; };
struct numeric_group { primitive_name primitive; group_name group; std::vector<numeric_vector> vectors; };
[[nodiscard]] read_result<std::vector<numeric_index_entry>> read_numeric_index(std::string_view text);
[[nodiscard]] read_result<numeric_group> read_numeric_group(std::string_view text);
[[nodiscard]] std::string make_numeric_id(numeric_index_entry const& entry);   // <primitive>.<group>
[[nodiscard]] std::string make_numeric_path(numeric_index_entry const& entry); // relative to tests/oracle
[[nodiscard]] std::optional<int> parse_integer(std::string_view token);        // signed
```

```ts
// tools/oracle, in TypeScript's notation
// was: no numeric, which holds the exports of decision 30's six modules
export interface Upstream { core: object; probe: object; fixtures: object; sweep: object; numeric: object }
export interface NumericGroup { primitive: string; group: string; vectors: {inputs: string[]; results: string[]}[] }
export function gatherNumericGroups(upstream: Upstream): NumericGroup[]; // numeric_corpus.mjs
export function formatVectors(group: NumericGroup): string;              // numeric_format.mjs, with the next two
export function formatNumericIndex(groups: readonly NumericGroup[]): string;
export function parseVectors(text: string): NumericGroup;                // shares no code with formatVectors
```

```text
tests/oracle/numeric/index.txt          in oracle §1's notation, with its number and flag
  skeleton_numeric_index 1              then oracle index.txt's upstream, runtime and compiler lines
  files <count>
  file <primitive> <group> <count>                                             *
  end
<primitive>/<group>.vectors
  skeleton_numeric 1
  primitive <primitive>
  group <group>
  vectors <count>
  vector <i> <inputs> = <results>                                              *
  end
values, in the declaration's order of parameters and fields:
  double, int, scalar role    one number       bool        one flag          enumerator  its C++ spelling
  vector2, vector role        x y              segment, ray  two vectors     matrix3_row three numbers
  span                        <count>, then the values                       optional    0, or 1 then the value
  a constant                  primitive constants, the group its name: no input, one result
  sort by answers             <count> <answers> = <ids>: count² digits 0|1 as one token, row a column b being
                              precedes(a, b), and - for none; ids are the positions the items had
  sort by keys                <count> <numbers> = <ids>: precedes(a, b) is key a - key b < 0
```

## 2. Decisions / Specification

### What is this node's

1. **This node owns exactly §1's primitives**, and the rest belong to these nodes:

   | Upstream | Node |
   |---|---|
   | `makeSkeletonNormalisation` and carrying values across it, canonicalisation, the weight door, the loop conflicts (`edgesCross`, `edgesTouch`, degenerate hole, nesting), `resolvePerceptualFloor` | 6 |
   | arrivals, the moment bar, linkage runs, event orders, `determinant3`, `distanceAlongRay`, every comparator | 7, 8 |
   | strip and offset predicates and constants, `atan2` (scope 26, DIFF-47) | 10 |
   | `Math.floor` in recursion's clamps, `ensureClockwise`; then `log`, `sin`, `cos`, `imul` and mulberry32 | 11; 15 |

2. **What nothing would call gets no declaration** (LE.R16): `assertIsNumber`, and `fp_compare` and `makeBisectedBasis`,
   for which a search found no caller. `areEqual` and the two halves of `angularResolution` are internal to their
   callers. The error-budget functions are not ported (DIFF-09), and the three rounding bounds that decide are.
3. **This node adds no public header and changes none** (SSC.D109, node 4 4): it includes node 4's `vector2.h` and
   `floor_lengths.h`, so the changelog has no API change and no output change from it.
4. **Operands of one operation share a type and a different role is typed** (scope 68): the two
   vectors of `cross` are operands, while a ray's source and basis, a segment's ends and the clockwise and widdershins
   parents are roles. The pun check runs over every struct of §1, node 4 running it for the public types (SSC.D110).

### Fidelity

5. **Each function evaluates its upstream body's operations in that order with those comparisons** (CSAFE.R16, DIFF-45,
   DIFF-48), taking `compute_hypotenuse_slow` where upstream writes `Math.hypot` and the root of squares where it writes
   that *(amended by SSC.D297)*.
6. **A comparison keeps its form and is never negated**, as the two differ on NaN:
   - `intersect_segments` rejects on `tA < 0 || tA > 1 || tB < 0 || tB > 1`, so a NaN parameter is returned as a hit;
   - a guard written `<=` a rounding bound lets NaN through, and `normalise_vector` substitutes (0, 0) for exactly 0;
   - `is_sine_below`, `are_same_point` and `is_endpoint_touch` are strict, so equality with the bar is false.
7. **`intersect_rays` tests the winding twice**: it exchanges the rays unless `winding >= 0`, and exchanges the
   distances back only if `winding < 0`, so a NaN winding returns the second ray's distance first.
8. **`make_weighted_bisected_basis` scales the clockwise basis by the widdershins weight**, and the negated widdershins
   basis by the clockwise weight. Worked: (1, 0) and (0, 1) with clockwise weight 1 and widdershins weight 3 sum to
   (3, 1), giving (0.9487, 0.3162) and never (0.3162, 0.9487). A sum within its rounding bound gives the clockwise
   basis rotated clockwise: (1, 0) gives (0, -1).
9. **An empty ring has area 0 and perimeter 0 and holds no point, and fewer than four vertices never cross.** Crossings
   are searched in upstream's order and carry their two edges alone, as nothing that is ported reads more (DIFF-02).

### JavaScript's meanings

10. **Each construct of upstream's has one form here** (CSAFE.R16, SSC.D90):

    | Upstream | Here | C++'s lookalike |
    |---|---|---|
    | `Math.min`, `Math.max` of doubles | `minimum`, `maximum`: NaN if either is, -0 below +0 | `std::min`, `std::max` do neither |
    | spread, or after a fixed value as in `Math.max(0, ...v)` | `minimum_of` (none: +infinity), `maximum_of` (none: -infinity), nested in `maximum(0, ...)` | an empty range's `min_element` is undefined to read |
    | `Math.min`, `Math.max` of ids | `std::min`, `std::max`, with an empty spread's infinity written out by its node | none on integers |
    | a comparison written out | that comparison: never the helper, nor the reverse (DIFF-29, DIFF-30) | none |
    | a number as a condition, or before `\|\|` | `is_truthy`: false for both zeros and NaN; if it may be absent, present and truthy | NaN converts to true; `has_value()` is true for 0 |
    | `x ?? d` | `value_or(d)`, keeping 0 and NaN | none |
    | `Math.round(Math.log2(side))` | `nearest_exponent`; there is no general round, as no other site exists | `std::round` sends ties from zero |
    | `2 ** exponent` | `power_of_two` | `std::pow` is the platform's |
    | `Number.isFinite`, `Number.isNaN` | `is_finite`, `is_nan` | `std::isnan` failed through the guard |
    | `Math.abs`, `Math.sqrt` | `std::fabs`, `std::sqrt` | none |

11. **Classification and the sign of zero read the bits by `std::bit_cast`** (SSC.F51), which joins foundation 9's
    allowed functions, having held in every build of §5 *(measured)*.
12. **A NaN that a helper makes is `0x7ff8000000000000`**, infinity stands where upstream writes it (DIFF-49), and
    `largest_finite_double` only where it writes `Number.MAX_VALUE`.

### `hypot`

13. **`compute_hypotenuse_slow` is the pinned runtime's `Math.hypot` of two numbers** (scope 27, DIFF-46) *(amended by
    SSC.D297)*: infinity if
    either is infinite, else NaN if either is NaN, else +0 if both are zero, else, with `m` the larger magnitude and
    `i`, `j` each magnitude divided by `m`, `sqrt(i * i + j * j) * m`. No call of more than two was found.
    *(amended by SSC.D297, SSC.D314)* The name `compute_hypotenuse` is now the fast form, `sqrt(x * x + y * y)` with an
    `assert` of its contract: both operands finite, the larger magnitude at most 4 and zero or at least 1e-150. It is no
    `Math.hypot` and has no call site in this node. A site takes it only when its operands are proven within that
    contract and the differential shows no bit change; every other site takes the slow form. Unit space alone proves no
    bound: differences of in-polygon vertices are at most 2.0001, but event and node positions can lie far outside, or
    differ by less than the floor of the contract, so events 50 and 52 take the slow form unless proven.
14. **For two operands the slow form is the V8 approach whole** *(amended by SSC.D297)*, as its sum's compensation is never non-zero where it is read
    *(inferred)*. It differed from the runtime on 0 of 4,001,849 pairs, and the root of squares on 1,497,922
    *(measured)*.
15. **Each notice arrives with its routine** (scope 5, foundation 17). `hypot`'s says that it follows V8's approach
    *(amended by SSC.D297: for the slow form; the fast form is a plain root and owes V8 nothing)*,
    with `Copyright 2014, the V8 project authors. All rights reserved.` and the BSD-3-Clause text of V8's licence, read
    in a copy bundled with installed software. `is_point_in_polygon` has PNPOLY's form, and its notice
    carries W. R. Franklin's text verbatim from the author's page, fetched under SSC.D113.

### The normalisation exponent

16. **`nearest_exponent` looks the double's bits up in this table and calls no logarithm** (scope 24, DIFF-16): with `k`
    the unbiased exponent and `f` the fraction's 52 bits, it is `k + 1` where `f >=` the threshold, else `k`
    *(measured)*. A threshold is `0x6a09e667f3` followed by the digits shown:

    | `k` | digits | `k` | digits |
    |---|---|---|---|
    | -1022..-513, 512..1023 | `ad2` | -32..-17, 16..31 | `bc5` |
    | -512..-257, 256..511 | `b50` | -16..-9, 8..15 | `bc9` |
    | -256..-129, 128..255 | `b8e` | -8..-5, 4..7 | `bcb` |
    | -128..-65, 64..127 | `bae` | -4..-3, 2..3 | `bcc` |
    | -64..-33, 32..63 | `bbd` | -2..1 | `bcd` |

    Worked: 1.5 has `k` 0 and `f` `0x8000000000000`, so 1, and 1.25 has `f` `0x4000000000000`, so 0.
17. **The table is written into the source as these 19 runs** (scope 45), and the exporter derives all 2,046 thresholds
    afresh: every double within 65,536 ulps of √2·2^k is evaluated, the answer must change exactly once, the binade's
    ends must give `k` and `k + 1`, and the first double that rounds up is the threshold. Under `--jitless` the search
    evaluates 1,024 ulps each side, and writes the same bytes.
18. **The committed proof is both sides of every threshold and both ends of every binade.** All 268,175,358
    evaluations in the windows were run *(measured)*, and outside them the answer moves only if `log2` errs by more
    than 100 ulps *(inferred)*.
19. **The domains are positive normal doubles and exponents -1022 to 1022**, which node 6's guards keep, and outside
    them neither function has undefined behaviour. Upstream's exponent -0 is the integer 0.

### The stable sort

20. **`sort_stably` is the one sort of `solver/` and is defined for any predicate** (scope 31, CSAFE.R18): it is bounded
    by the length, stays inside its span and adds no tie-break (CSAFE.R19).
21. **Only `compare(a, b) < 0` reaches the permutation**, so the predicate is that one test with the comparator's
    expression kept: NaN and both zeros do not precede. It held on 24,128 runs of 0 to 4,096 items *(measured)*.
22. **The template holds no floating-point operation, and a predicate that has one is defined in a guarded source**
    (foundation 9). A template taking a numeric comparator, instantiated unguarded, changed 5,640 of 19,200
    permutations under MSVC `/fp:fast` and 657 under clang `-fno-honor-nans`. The predicate form changed 0 *(measured)*.
    A named or lambda predicate in a guarded source kept its products unfused inside the template on ARM64 in a
    loosened unity build, at three levels under GCC and clang *(measured)*.
23. **Below 64 items the permutation is this rule**, read off the runtime's comparator calls and no third-party source
    *(measured)*:
    - fewer than two items are left as they are;
    - the leading run is the first two, with the answer `precedes(items[1], items[0])`, grows while
      `precedes(items[i], items[i - 1])` answers the same, and is reversed in place if that answer is true;
    - each later item in turn is inserted among those before it by bisection from `low = 0` and `high` = their count,
      with `middle = low + (high - low) / 2`: `precedes(item, items[middle])` sets `high = middle`, else
      `low = middle + 1`.
24. **For a consistent comparator the result is the one stable order at every length** (DIFF-51, DIFF-52), as ECMA-262
    requires *(inferred)*, and it was *(measured)* so.
25. **From 64 items it is a textbook stable merge sort** (DIFF-67, SSC.D112), defined for any predicate within
    decisions 20 to 22. Its shape decides the permutation under an inconsistent predicate, so it is fixed: top-down,
    the first part being the first `floor(n / 2)` items, each part sorted this way down to one item, and each merge
    taking from the second part only an item that precedes the first part's next one.
    `skeleton.numeric.sort_stably.diff_67` proves it under inconsistent predicates of 64 items and more: it ends, returns
    a permutation of what it was given, and gives the same one on every preset.

### Floating point

26. **Every definition that computes is in a guarded `.cpp`**: the private headers hold declarations, literal constants
    and the sort's template alone, because tests and hosts compile a header under their own mode (scope 30).
    *(amended by SSC.D297)* One more inline definition is allowed in a private header: `has_nan_bits` in
    `bit_classification.h`, a bit classification by `std::bit_cast` with no floating-point arithmetic, which `is_nan`
    and the slow `hypot` share. It was bit-identical to the out-of-line call on 10,000,000 inputs (SSC.F115)
    *(measured)*; the two calls cost about 3.1 ns of the slow form's 9.1.
27. **The primitives call `std::fabs`, `std::sqrt` and `std::bit_cast` and no other standard maths or algorithm over
    doubles.** `hypot` and the exponent are all that this node must own (scope 47): the rest that upstream's Core takes
    from `Math` is exact or correctly rounded, and `atan2`, `log`, `sin` and `cos` were found in nodes 10 and 15 alone.
28. **The gate gains the test of foundation 9's rule**, `tests/probes/numeric_unity.cpp`:
    - the host loosens by `#pragma GCC optimize("fp-contract=fast")`, then includes `<numeric>` and the standard headers
      the sources use, then every library source, loosening again after each;
    - it compiles by `aarch64-linux-gnu-g++ -std=c++20 -Os -ffp-contract=off -fno-exceptions -fno-rtti -c`, and the
      object must pass foundation 33's scan;
    - the standard headers precede the sources, as otherwise the plant did not fuse and proved nothing *(measured)*;
    - the plant, a scratch copy with one library function returning `std::inner_product`, must fail the scan, and gave
      1 fused instruction against the clean source's 0 *(measured)*.

### Oracle data

29. **Node 3's exporter writes and checks the vectors through its two operations** (oracle 52, SSC.D70), as oracle 23 to
    31's text under first lines of their own (oracle 32). Export removes what the numeric index no longer names.
    `<i>` counts from 0. §1's two readers, which node 4's library gains, read the index and a vector file through its
    `read_records`, `split_tokens` and parsers (node 4 14), and refuse what oracle 31 refuses (node 4 9).
30. **Upstream computes every expectation** (CT.R4): the exports of `core-functions`, `planar-geometry`,
    `intersection-edges`, `constants`, `normalisation` and `polygon-decomposition`, core's `SKELETON_NOISE_FLOOR`, and
    the runtime's `Math` and `toSorted`, with nothing reimplemented in the tool. A check on an input computes what
    decisions 31 and 32 require of it only by exact arithmetic or by observing upstream run, never by restating an
    upstream condition: branch coverage is observed from upstream, and the fusion group is checked against an exact fused
    evaluation.
31. **Each primitive has a file per group, and inputs come from the tool's own fixed-seed integer generator**:

    | Group | Contents |
    |---|---|
    | `hostile` | the 39 values of oracle 26: each, each pair, or for more inputs each value in each slot and in all at once |
    | `boundary` | 64: operands of each comparison equal and one ulp either side, both zeros, rings of 0 to 4, parallel, opposed and coincident operands |
    | `fusion` | 64, where a product is summed: operands whose fused evaluation differs |
    | `random` | 256: half in unit space, half across all binades |
    | `thresholds`, `binade_ends`, `powers` | decision 18's four doubles for each of 2,046 binades; 2^-1022 to 2^1022 |
    | `short_answers` | the sort: every answer matrix for 0 to 4 items, and 16 of random or skewed answers for each of 5 to 63 |
    | `keys` | the sort by tied keys with zeros and infinities, of 0 to 64, 128, 1,024 and 4,096 items |

32. **The export fails where a branch has no vector**: each intersection kind, each boolean's two answers, each optional
    empty and present, each fallback taken and not.
33. **The export is the same bytes under `--jitless`**, which evaluates 1,024 ulps each side in the threshold search
    (decision 17), and each answer matrix gives one permutation whether written as -1 and 1 or as fractions, infinities,
    zeros and NaN.
34. **A vector on overflowing input pins no defect**, as it states what the expression evaluates to (CT.R11,
    oracle 49). The extreme-extent issue's red test is node 6's, of the solve.
35. **About 7 MB is committed, as the user agreed** (SSC.D113), by an estimate from these shapes and counts: 5 MB
    scalar, 1.7 MB sort answers, 0.5 MB the rest. The exact size is *(unmeasured)* until the exporter exists.

### Tests and tiers

36. **The suite is `skeleton.numeric` with one test per file, `skeleton.numeric.<primitive>.<group>`**, from a table
    over what `read_numeric_index` returns (CT.R3). A failure names each vector by `<i>` with both values' bits.
37. **Tests call the private functions through their headers** (foundation 13), with no seam or tolerance, NaN equal by
    being NaN and all else by bits. None is red: no primitive has an issue note, and a differing bit is a porting bug.
38. **Each unit closes as [verification](./verification-decisions.md) 2 to 5 say** (amended by SSC.D208). The node
    exits on `gate`, the unity probe and plant in it, and `oracle check`, and completes with
    `verified_by: [skeleton.numeric]`.

### What waits

39. **The parts wait as follows, and on nothing else** (SSC.D116):

    | Part | Waits on |
    |---|---|
    | the vector exporter and the vectors | node 3's exporter, merged into the arc's branch |
    | all C++, the manifest, `verify all` | node 1's unit 2's first verified loop (SSC.D158), and node 4's public headers |
    | the differential tests | node 4's reader (oracle 51, node 4 14) |
    | the unity probe's place in the gate, and the node's completion | node 1's gate |

## 3. Deferred (explicitly out of scope)

- Exact rounding of the exponent (candidate DIFF-16), and faster algorithms: after parity.
- `atan2`, `log`, `sin`, `cos`, `floor`: the node that first needs each owns or measures it.
- Accessors over strong types (scope 68).

## 4. Retirement

- The notices file's sentence that no third-party code is included yet (foundation 17).

## 5. What was probed

Node 24.6.0 on Windows x64 and the toolchains of SSC.D68, writing only to a scratch directory; upstream at the pin.

- **JavaScript:** the table, 19 runs of 10 thresholds, came out the same optimised over windows of 65,536 ulps and,
  over 1,024, with `--no-opt` and with `--jitless`. In all three `hypot`, the extrema on every pair and triple of 43
  hostile values, and the powers of two gave 0 differences.
- **C++:** prototypes of classification, extrema, `hypot`, the exponent, powers, cross, dot and a sum of squares gave
  0 differences on 2,831,577 vectors in each of 22 builds: MSVC 19.44, VS clang 19.1.5, GCC 15.2 and clang 21, x64 and
  ARM64 under QEMU, with FMA, fast, contraction, `-Os` unity, no-NaN and UBSan builds among them. §1 compiled under
  VS clang, and none of its 110 ordered pairs of differently typed fields or parameters puns.
- **Sort to 63:** the rule matched calls and permutation on every answer path for 2 to 10 items (5,213,002 at 10) and
  on 1,152,000 runs up to 63, and in C++ as a predicate on 19,200 matrices in six builds. It first fails at exactly 64,
  under random answers in 200 of 200 trials.
- **Upstream's sorts:** over the 1,071 cases and 360 recursion trees, lists reach 4,032 and 7,341 calls had 64 or more.
  None of those checked was inconsistent (114 over 1,024 items were not checked), and all gave the short rule's order.
- **DIFF-67 is reachable:** in 47,840 weighted regular polygons, 1,469 sort calls, all of 64 items or more,
  differed from a textbook merge sort. Over 144,158 accepted solves of such input, the short rule standing in from 64
  reordered a list in 3,991 and changed the result of 2, and the merge sort 3,732 and 1, all of them complete solves.
- **The witnesses:** both sorts change the regular 27-gon weighted
  `1,1,1,1,3,1,3,1,3,3,3,1,1,3,3,3,1,1,1,3,3,1,3,1,1,1,1`, and the short rule also the regular 23-gon, vertex `i`
  of `n` being at `(cos(-2πi/n), sin(-2πi/n))`. The 23-gon's weights are
  `3,1,3,1,3,3,3,1,1,1,1,1,1,1,1,3,3,1,3,1,1,3,1`. There `layerWindow` sorts 64 events by `byArrival`; both solves,
  upstream's own and the short rule's, are complete with no diagnostic, and two node positions differ by up to
  2.2e-16.
- **Found beside the work:** decision 16's table differs from exact rounding up to 251 ulps from a half step, in
  341,982 doubles *(inferred from the table)*.
- **Not run:** the vector, intersection, predicate and tolerance ports, the exporter, the reader, CMake, the gate, lint,
  ASan, ARM64 hardware and another Node.
- **Absences:** "no caller", "no other site" and "found in nodes 10 and 15 alone" rest on searches of upstream's
  `straight-skeleton` directory for the names, for `Math.` and for ` ** `.
