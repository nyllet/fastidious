"""Reading a tuple from the end

There is no `std::get<-1>`, but a tuple carries its width in its type, so `-1` is
`width - 1` and the element type is known with it: `triple[-1]` is
`std::get<2>(triple)`, a str, and `triple[-3]` is the int at the front. An index past
either end is refused, since the width says so before anything runs.
"""


def main() -> None:
    """Ask for elements of a tuple counted from the end"""
    triple: tuple[int, float, str] = (1, 2.5, "three")
    print(triple[-1] + "!")
    print(triple[-2])
    print(triple[-3] + 1)


if __name__ == '__main__':
    main()
