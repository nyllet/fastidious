"""A docstring may hold backslashes, and an even run of them still closes it.

A backslash escapes the character after it, so \\ is one backslash and \" is one
quote, and neither reaches the closing delimiter. An odd run does reach it and escapes
a quote, which is a syntax error python reports and
tests/negative/syntax/docstring_ending_in_a_backslash.py pins.

What this file asks is that the accepting side still works: the text is prose, it is
copied into the generated doxygen comment as it was given, and the program runs. A
backslash ending a line of a block comment cannot run on the way it can in a '//'
one - the line it splices to is the comment's own, which still closes it.

This docstring ends on two backslashes, which escape only each other: \\"""


def main() -> None:
    """Print a line, so the two languages have something to compare."""
    print("a docstring may hold backslashes")


if __name__ == "__main__":
    main()
