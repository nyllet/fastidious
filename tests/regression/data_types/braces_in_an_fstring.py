"""A literal brace in an f-string, written the way python writes one

`{` opens a placeholder, so python spells a brace that is meant to be text by doubling
it: `{{` is one `{` and `}}` is one `}`. Both stand for a single character, and this
file prints text holding each of them beside a real placeholder.

**The doubling is resolved while lexing, and that is the whole of it.** The text of an
f-string becomes an ordinary c++ string literal - only a format spec ever reaches
`std::format`, as `print(f"{value:.2f}")` does - so a brace in the text needs no second
escaping, and carrying the pair through unchanged is what would print it twice.

A lone `}` is refused, and `tests/negative/syntax/lone_brace_in_an_fstring.py` is that:
the doubled form is how the text says it, which is what makes the single one an error
rather than a choice.
"""


def main() -> None:
    """Print braces as text, alongside placeholders that are not text"""
    count = 2
    value = 1.5
    print(f"a close brace: }} after {count}")
    print(f"an open brace: {{ after {count}")
    print(f"both: {{{count}}} done")
    print(f"a spec too: {{{value:.2f}}} done")
    print(f'single quoted: {{ and }} with {count}')


if __name__ == '__main__':
    main()
