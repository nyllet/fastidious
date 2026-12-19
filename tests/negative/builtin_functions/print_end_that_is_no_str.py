"""print()'s end and sep given something other than a str

python raises its TypeError while running, in the words this is refused with:

    end must be None or a string, not int

mypy refuses it too.
"""


def main() -> None:
    """End and separate with numbers"""
    print("one", end=1)
    print("two", "three", sep=2)


if __name__ == '__main__':
    main()
