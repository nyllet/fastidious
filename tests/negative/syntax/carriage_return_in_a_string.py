"""A carriage return inside a string literal

python ends a line at a lone carriage return, so the string opened before it is
never closed and the file is a `SyntaxError: unterminated string literal`. The
wording here is python's.

Nothing else about the return is visible: a string pattern that let one through
would read `'/etc/' + 'pas<CR>swd'` as a single literal spelling `/etc/passwd`,
turning a file python cannot parse into a program that runs and says nothing.

A comment has the same hole and its own test, `syntax/carriage_return_in_a_comment.py`;
there the text after the return begins with a `#` and becomes a preprocessor
directive in the generated c++. Both are the same disagreement about where a line
ends, which is why the windows line ending - a return with a newline after it -
keeps a message of its own.

**The bytes are the test**, so this file is marked `-text` in `.gitattributes`.
"""


def main() -> None:
    """Open a string and end the line inside it"""
    where = '/etc/' + 'passwd'
    print(where)


if __name__ == "__main__":
    main()
