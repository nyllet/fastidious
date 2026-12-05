"""A string literal holding a null character

python counts characters and goes on past a NUL. c++ writes the literal into a
`const char[]`, where a NUL is where the string ends - so `'a\0b'` is three characters
in python and one in the generated program. **Nothing fails: it prints a different
answer**, which is worse than a file that will not compile, and is why fastidious
refuses the spelling rather than leaving it to be discovered.

All four ways of writing it are refused - `\0`, `\00`, `\000` and `\x00`. An octal
escape that is not a NUL is untouched: `\07` and `\012` mean the same in both languages
and are accepted.

**python and both linters are content with this file**, so the argument is the c++ one.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Count the characters of a string that holds a null"""
    text = "a\0b"
    print(len(text))


if __name__ == '__main__':
    main()
