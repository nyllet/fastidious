"""a list built in the call, where the function reads what it changed

add_elem appends and then prints, so the call does something python shows: it writes
[1, 2, 3, 4] and the program means what it says. fastidious refuses it, a parameter the
body changes being a plain reference, which c++ will not bind to a value built on the
spot.

What is waited for is the temporary written out with a name of its own, which is what a
c++ author writes by hand here - a block around a call that is a statement of its own,
or a helper that materialises the value for the length of the call. The temporary lives
to the end of the full expression either way, so the reference is good for exactly as
long as the call runs.

An argument the function changes and never reads is a different matter and is refused
for good, in tests/negative/functions/changed_argument_that_is_not_a_name.py.
"""


def add_elem(values: list[int], element: int) -> None:
    """add one element to the incoming list and say what it holds"""
    values.append(element)
    print(values)


def main() -> None:
    """append to a list built on the spot"""
    add_elem([1, 2, 3], 4)


if __name__ == '__main__':
    main()
