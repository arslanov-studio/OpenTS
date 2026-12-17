#!/usr/bin/env python3
"""Rewrites 32-bit `long` to `int` in engine sources.

Win32 and x64 MSVC builds give `long` 32 bits, while LP64 Linux gives it 64. Saves, network
packets and on-disk structures store these widths, so the Linux port keeps them by spelling
the type `int`. `long long` and `long double` stay, and comments, string literals and
character literals are left as written. Run from the repository root.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "code")
SKIP = {"platform", "thirdparty"}

# One alternation that matches, in source order, everything that must not be edited.
OPAQUE = re.compile(
    r"//[^\n]*"                    # line comment (a trailing backslash continuation is rare here)
    r"|/\*.*?\*/"                  # block comment
    r'|"(?:\\.|[^"\\\n])*"'        # string literal
    r"|'(?:\\.|[^'\\\n])*'",       # character literal
    re.S,
)

RULES = [
    (re.compile(r"\bunsigned\s+long\s+int\b"), "unsigned int"),
    (re.compile(r"\bsigned\s+long\s+int\b"), "int"),
    (re.compile(r"\blong\s+int\b"), "int"),
    (re.compile(r"\bunsigned\s+long\b(?!\s+(long|double)\b)"), "unsigned int"),
    (re.compile(r"\bsigned\s+long\b(?!\s+(long|double)\b)"), "int"),
    (re.compile(r"(?<!\blong\s)\blong\b(?!\s+(long|double)\b)"), "int"),
]


def rewrite_code(chunk: str) -> str:
    for rx, repl in RULES:
        chunk = rx.sub(repl, chunk)
    return chunk


def rewrite(text: str) -> str:
    out, last = [], 0
    for m in OPAQUE.finditer(text):
        out.append(rewrite_code(text[last:m.start()]))
        out.append(m.group(0))
        last = m.end()
    out.append(rewrite_code(text[last:]))
    return "".join(out)


changed = 0
for path in sorted(ROOT.rglob("*")):
    if path.suffix not in {".cpp", ".h", ".hh", ".hpp", ".c", ".inl"}:
        continue
    if SKIP & set(path.relative_to(ROOT).parts):
        continue
    text = path.read_text(encoding="utf-8", errors="surrogateescape")
    new = rewrite(text)
    if new != text:
        path.write_text(new, encoding="utf-8", errors="surrogateescape")
        changed += 1
print(f"{changed} files rewritten")
