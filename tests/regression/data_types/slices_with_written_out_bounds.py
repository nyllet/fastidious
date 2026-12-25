"""Slices of lists and strs whose bounds are written out

A slice becomes `std::ranges::to` over `std::views::drop` and `std::views::take`,
which stop at the end where `begin() + n` would run past it - so a bound beyond
the end, or a stop before the start, gives what python gives rather than undefined
behaviour. A str slice is a `std::string` even of a constant, which is a view:
python's slice is a new str, whatever it was taken of.

`[:]` copies the whole list, which is why changing the copy leaves the list as it
was. A colon inside a bracket of an f-string placeholder is a slice's, and only one
outside every bracket starts the format specification.
"""
import sys

GREETING = "hello"


def words() -> list[str]:
    """Some words, built where the caller cannot see them"""
    return ['alpha', 'beta', 'gamma', 'delta']


def main() -> None:
    """Slice in every shape the bounds allow"""
    first = len(sys.argv)
    numbers = [first, first + 1, first + 2, first + 3, first + 4]
    print(numbers[1:])
    print(numbers[:2])
    print(numbers[1:3])
    print(numbers[3:1])
    print(numbers[2:100])
    print(numbers[10:])
    print(len(numbers[2:]))
    copy = numbers[:]
    copy.append(0)
    print(numbers, copy)
    text = words()[0] + str(first)
    print(text[1:], text[:4] + "!")
    print(GREETING[1:3], "abcdef"[2:4])
    print(words()[1:3])
    print(f"{numbers[1:3]} and {GREETING[1:3]!r} and {GREETING[0:2]:>5}")


if __name__ == '__main__':
    main()
