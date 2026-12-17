"""A blank line inside brackets, which joins the lines around it as any newline there does

A newline inside brackets continues the statement rather than ending it, and a blank
line is no different: no INDENT or DEDENT comes of it either.
"""


def main() -> None:
    """Build a list over several lines, one of them blank, and print it"""
    numbers = [
        1,

        2
    ]
    print(numbers)


if __name__ == '__main__':
    main()
