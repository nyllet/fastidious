"""Two calls that print, in one argument list

python works the arguments out left to right and prints alpha before be. c++ leaves
the order to the compiler, and g++ prints be first. One printing call beside parts
that print nothing is accepted, the order then showing in nothing.
"""


def announce(label: str) -> int:
    """Say the label and answer its length"""
    print(label)
    return len(label)


def collect(first: int, second: int) -> int:
    """Join two counts into one number"""
    return first * 100 + second


def main() -> None:
    """Print twice while working one value out"""
    print(collect(announce('alpha'), announce('be')))


if __name__ == '__main__':
    main()
