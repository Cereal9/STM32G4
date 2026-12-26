#!/usr/bin/env python3
"""Reject inline ifs in C: braceless or single-line bodies, and the ?: operator."""
import re
import sys

TOKEN = re.compile(
    r'//(?:\\\n|[^\n])*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)


def blank(match):
    """Replace comments and strings with spaces, keeping line numbers."""
    return re.sub(r"[^\n]", " ", match.group())


def skip_space(text, i):
    while i < len(text) and text[i].isspace():
        i += 1
    return i


def close_of(text, i, opening, closing):
    depth = 0
    while i < len(text):
        if text[i] == opening:
            depth += 1
        elif text[i] == closing:
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return -1


def check(source):
    text = TOKEN.sub(blank, source).replace("\\\n", " \n")
    # #if, #elif and #else are preprocessor lines, not C statements.
    text = re.sub(r"(?m)^[ \t]*#[ \t]*(?:if|ifdef|ifndef|elif|else|endif|error|warning|include)\b.*",
                  lambda m: " " * len(m.group()), text)
    problems = []

    def report(pos, message):
        problems.append((text.count("\n", 0, pos) + 1, message))

    do_while_ends = set()
    for m in re.finditer(r"\bdo\b", text):
        start = skip_space(text, m.end())
        if text[start:start + 1] == "{":
            end = close_of(text, start, "{", "}")
            if end >= 0:
                do_while_ends.add(skip_space(text, end + 1))

    for m in re.finditer(r"\b(if|for|while|switch|else|do)\b", text):
        word = m.group(1)
        if word == "while" and m.start() in do_while_ends:
            continue
        body = skip_space(text, m.end())
        if word in ("if", "for", "while", "switch"):
            if text[body:body + 1] != "(":
                continue
            end = close_of(text, body, "(", ")")
            if end < 0:
                continue
            body = skip_space(text, end + 1)
        elif word == "else" and re.match(r"if\b", text[body:]):
            continue
        if text[body:body + 1] != "{":
            report(m.start(), f"'{word}' needs braces with the body on its own lines")
            continue
        end = close_of(text, body, "{", "}")
        if end >= 0 and "\n" not in text[body:end]:
            report(m.start(), f"'{word}' body must be on its own lines")

    for m in re.finditer(r"\?", text):
        report(m.start(), "'?:' is not allowed, use if and else")
    return sorted(problems)


def main():
    failed = False
    for path in sys.argv[1:]:
        with open(path, encoding="utf-8") as handle:
            for line, message in check(handle.read()):
                print(f"{path}:{line}: {message}", file=sys.stderr)
                failed = True
    return int(failed)


if __name__ == "__main__":
    sys.exit(main())
