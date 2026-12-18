"""The types that are always taken by value (CSAFE.R25, foundation decision 55, SSC.D122): data, and nothing else.

`skeleton-value-parameter` reads these lists, and reviewers cite them. A project type stays here only up to two machine
words, so a longer one, such as a segment or a ray, stays with the reviewers. A pointer to const of a type in
`POINTER_EXEMPT` is not refused, because the type's pointer is how a text is passed.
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
POINTER_EXEMPT = ("char",)
