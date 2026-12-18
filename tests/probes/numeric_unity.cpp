// Numeric decision 28, which every library source joins: its object, built for ARM64 at -Os, must hold no fused
// instruction though a host loosens contraction.
// The standard headers precede the sources, as otherwise a planted inline function did not fuse and proved nothing, and
// the pragma is repeated because each source's guard restores the mode it found.
#pragma GCC optimize("fp-contract=fast")

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <utility>
#pragma GCC optimize("fp-contract=fast")
#include "fp_environment.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "number_semantics.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "hypotenuse.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "binary_exponent.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "tolerances.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "vector_math.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "ray_intersection.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "planar_geometry.cpp"
#pragma GCC optimize("fp-contract=fast")
#include "loop_crossing.cpp"
#pragma GCC optimize("fp-contract=fast")
