"""A dict literal written inside an f-string placeholder

The braces of the literal nest inside the braces of the placeholder, and so does the
colon between key and value, which is not the start of a format spec. python asks
for a space between the two opening braces, which would otherwise be a doubled
brace standing for one written out.
"""


def main() -> None:
    """Print a value looked up in a dict written in the placeholder"""
    print(f"{ {1: 2}[1] }")


if __name__ == '__main__':
    main()
