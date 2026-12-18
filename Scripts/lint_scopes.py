"""Where a position in a C++ source stands: the braces open around it, and what each of them opens.

Lint decisions 54, 63 and 73. The text rules that read static state, `static` functions and pointer types share this
walk, so that it has one home.
"""

from __future__ import annotations

import re

from lint_source import DIRECTIVE

ATTRIBUTES = r"(?:\[\[[^\]]*\]\]\s*|\balignas\s*\([^()]*\)\s*)*"
TEMPLATE_ARGUMENTS = re.compile(r"<[^<>;{}]*>")
PARENTHESISED = re.compile(r"\([^()]*\)")
# The names and parentheses a requires-clause joins, each parenthesis collapsed to `#` first.
REQUIRES_CLAUSE = re.compile(r"\brequires\b\s*(?:[\w:]+|#)(?:\s*(?:&&|\|\|)\s*(?:[\w:]+|#))*")
PREPROCESSOR_LINE = re.compile(rf"{DIRECTIVE}.*$", re.MULTILINE)
DECLARING_KEYWORD = re.compile(r"\b(?:class|struct|union|namespace|enum|extern)\b")
BRACES_IN_AN_EXPRESSION = re.compile(r"\{\}(?=\s*[)>,])")  # they open no scope, and would cut a head in two
SCOPE_TOKEN = re.compile(r"[;{}]")
FUNCTION = "function"  # a function's body, or any block within one
NAMESPACE = "namespace"  # a namespace's, or an `extern` block's
CLASS = "class"  # a class's, struct's or union's
OTHER = "other"  # an enum's


def collapsed(pattern: re.Pattern[str], replacement: str, text: str) -> str:
    """The text with the pattern replaced until none is left, so that what nests goes from the inside out."""
    replaced = 1
    while replaced:
        text, replaced = pattern.subn(replacement, text)
    return text


def without_arguments(text: str) -> str:
    """The text without its attributes and its template argument lists, which say nothing of what it declares."""
    return collapsed(TEMPLATE_ARGUMENTS, "", re.sub(ATTRIBUTES, "", text))


def without_expression_braces(code: str) -> str:
    return BRACES_IN_AN_EXPRESSION.sub("  ", code)


def opens_function(head: str) -> bool:
    """Whether the brace after this head opens something other than a class or a namespace."""
    head = without_arguments(PREPROCESSOR_LINE.sub("", head))
    # A constrained class head holds parentheses that are no parameter list.
    head = REQUIRES_CLAUSE.sub("", collapsed(PARENTHESISED, "#", head))
    return bool(re.search(r"[(#]", head)) or not DECLARING_KEYWORD.search(head)


def head_kind(head: str) -> str:
    """What the brace after this head opens."""
    if opens_function(head):
        return FUNCTION
    keyword = DECLARING_KEYWORD.search(without_arguments(PREPROCESSOR_LINE.sub("", head)))
    kinds = {"class": CLASS, "struct": CLASS, "union": CLASS, "namespace": NAMESPACE, "extern": NAMESPACE}
    return kinds.get(keyword[0] if keyword else "", OTHER)


def namespace_components(head: str) -> list[str]:
    """The names a namespace head qualifies, as `skeleton_solver` and `detail` in `namespace skeleton_solver::detail`."""
    return re.findall(r"\w+", without_arguments(PREPROCESSOR_LINE.sub("", head)).partition("namespace")[2])


def open_heads(code: str, offset: int) -> list[str]:
    """The head of each brace still open before the offset, outermost first."""
    opened: list[str] = []
    head_start = 0
    code = without_expression_braces(code[:offset])
    for match in SCOPE_TOKEN.finditer(code):
        if match[0] == "{":
            opened.append(code[head_start:match.start()])
        elif match[0] == "}" and opened:
            opened.pop()
        head_start = match.end()
    return opened


def in_function_body(code: str, offset: int) -> bool:
    heads = open_heads(code, offset)
    return bool(heads) and opens_function(heads[-1])


def at_namespace_scope(code: str, offset: int) -> bool:
    """Whether every brace open around the offset is a namespace's, or none is open."""
    return all(head_kind(head) == NAMESPACE for head in open_heads(code, offset))
