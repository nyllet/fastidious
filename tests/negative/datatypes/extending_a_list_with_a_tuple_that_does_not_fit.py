"""Extending a list with a tuple it cannot take

python extends a list with the elements of a tuple, so each element has to be what the
list holds: mypy refuses a float or a str among the elements of a list of int, with `+=`
and with `extend()` alike, and so does fastidious.

A tuple a call answers is refused as well, though python takes it. Its elements are
reached one at a time with `std::get`, which would make the call once for each of them.

The expected diagnostics are checked in beside this file.
"""


def pair_of() -> tuple[int, int]:
    """A pair to extend with"""
    return (1, 2)


def main() -> None:
    """Extend a list of int with what does not fit"""
    numbers = [1, 2]
    numbers += (0.5, 1)
    numbers.extend(("a", 1))
    numbers += pair_of()
    numbers.extend(pair_of())
    print(numbers)


if __name__ == '__main__':
    main()
