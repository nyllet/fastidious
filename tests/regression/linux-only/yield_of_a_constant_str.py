"""A generator handing out a module constant str

A str constant is a std::string_view, and a generator of std::string will not take one
without being asked, so the yield builds the string it hands out.
"""

from collections.abc import Iterator

LABEL = "first"


def labels() -> Iterator[str]:
    """Hand out two labels"""
    yield LABEL
    yield "second"


def main() -> None:
    """Print them"""
    for label in labels():
        print(label)


if __name__ == '__main__':
    main()
