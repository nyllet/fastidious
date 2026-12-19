"""Taking an element off a list by a position that names neither end

`pop(0)` and `pop(-1)` are each a line of c++, and are
tests/regression/data_types/popping_by_position.py. Any other position, written out or
held in a name, goes to `fastidious::pop` in usr/include/fastidious/element.hpp with the
position beside the list: it counts from the end for a negative one as python does, and
asks whether an element is there before `erase()` is let near it, since `erase()` past
the end is undefined behaviour where python raises IndexError.

A pop whose answer nothing reads still asks that question, so it is the same call with
the answer left where it falls.

That IndexError carries python's own text, so the handler here can print what it caught
and match python byte for byte.
"""


def main() -> None:
    """Pop from the middle, written out and held in a name, then from too far"""
    values = [1, 2, 3, 4, 5, 6]
    where = 1
    print(values.pop(2))
    print(values.pop(where))
    values.pop(-2)
    print(values)
    try:
        print(values.pop(5))
    except IndexError as error:
        print(error)
    print(values.pop())
    print(values.pop(0))
    print(values.pop(where - 1))
    try:
        print(values.pop(where))
    except IndexError as error:
        print(error)


if __name__ == '__main__':
    main()
