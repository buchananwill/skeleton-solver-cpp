"""The types that are always taken by value (CSAFE.R25, foundation decision 55, SSC.D122): data, and nothing else.

`skeleton-value-parameter` reads these lists, and reviewers cite them. A parameter of a listed type that is a reference
to const, an rvalue reference to const, a pointer to const or a view of it is refused; a mutable reference is allowed.
Every `enum class`, and every alias of a listed type or of a `strong_value` over one, declared in the same file is
listed too. A project type stays here only up to two words, so a longer one, such as a segment or a ray, stays with the
reviewers.
"""

from __future__ import annotations

BUILTINS = (
    "bool", "char", "char8_t", "char16_t", "char32_t", "wchar_t", "signed char", "unsigned char",
    "short", "unsigned short", "int", "unsigned", "unsigned int", "long", "unsigned long",
    "long long", "unsigned long long", "float", "double", "long double",
)
STANDARD = (
    "std::size_t", "std::ptrdiff_t", "std::int8_t", "std::int16_t", "std::int32_t", "std::int64_t",
    "std::uint8_t", "std::uint16_t", "std::uint32_t", "std::uint64_t", "std::byte", "std::string_view",
)
VIEW_TEMPLATES = ("std::span",)
PROJECT = ("vector2",)
