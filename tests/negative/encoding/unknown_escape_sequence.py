"""A backslash python does not read as an escape

python knows `\\n`, `\\t`, `\\\\`, either quote, `\\a\\b\\f\\r\\v`, an octal digit,
`\\x`, and the unicode forms `\\N`, `\\u` and `\\U`. A backslash in front of anything
else is not an escape at all, and **python warns about it**: *is an invalid escape
sequence. Such sequences will not work in the future.* So this sits at the floor, and
on the near side of a change python has already announced.

It matters more than the warning suggests, because c++ reads the same text and does not
agree about it. Three ways it goes wrong, all measured: `\\d`, `\\8` and a backslash
before a space stop the generated program compiling, while **`\\?` and `\\e` change the
string silently** - c++ has an escape for the first and a gnu extension for the second,
so `a\\?b` is four characters in python and three in the generated program. That silent
pair is why this is refused here rather than left to the c++ compiler.

Both spellings are checked, a plain string and an f-string, because the text of an
f-string reaches the generated c++ by a route of its own - a rule written for one would
leave the other saying something else. They are reported together, the rule living in
one pass.

**The third line is the position a scan of the text cannot see.** An f-string's literal
piece stops at the `{` of the placeholder after it, so a backslash at the very end of
one escapes a character held by the next token - and what it escapes is that brace.
python reads `\{` and warns about it like any other unknown escape; the generated c++
is worse than different, the backslash escaping the literal's own closing quote so that
the source will not compile. An EVEN run escapes itself and is left alone, which is
what `f"a\\{name}"` writes and what python reads there too.

Note the backslashes above are doubled, so that this docstring is itself the thing it
describes: a bare one in front of an `x` is what python calls a truncated escape, and
the file would be refused for that instead.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Print two strings python would warn about"""
    name = 'world'
    print("a\?b")
    print(f"a\eb{name}")
    print(f"a\{name}")


if __name__ == '__main__':
    main()
