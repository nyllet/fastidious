"""A file saved with windows line endings

Every line here ends CRLF rather than LF. **python does not care** - it reads the file
fine and prints hello - and nor do mypy, pyflakes or pylint. fastidious refuses it, and
this is one of the places it is deliberately stricter than its linters.

A carriage return is not a character the author typed, and carrying it through would
put it in the generated c++ as well. Refusing is cheap and the fix is one command,
which the message names:

    this file has windows line endings. fastidious reads unix ones, so convert it
    first - 'dos2unix' does it, as does saving the file again from an editor set to
    unix endings

Letting the catch-all rule answer instead prints *Unexpected input: \'^M\'* - a control
character echoed back at someone who cannot see it in their editor either, and no
hint of what to do about it.

**The assignment below is exactly 120 characters**, which is the line limit, and it is
that length on purpose. The carriage return makes it 121 bytes, so the length check in
main.cpp would report it as one character over - true of the bytes and useless to act
on. That check declines to answer when it sees a carriage return, and leaves the
lexer to say what is really wrong. Shorten that line and this file stops testing it.

**This file must keep its CRLF endings to mean anything**, which is why .gitattributes
marks it. Without that, a checkout with core.autocrlf set could rewrite it to LF and
the test would quietly start passing for the wrong reason.
"""


def main() -> None:
    """Print a greeting, from a line that is exactly at the limit"""
    message = "yyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyy"
    print(message)


if __name__ == '__main__':
    main()
