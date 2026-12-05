"""Reading a tuple from the end should work

NOT SUPPORTED YET. fastidious rejects this with

    a tuple cannot be indexed from the end. python counts backwards from -1, which
    c++ has no equivalent of for a tuple. Count from the front instead

There is no `std::get<-1>`, but a tuple carries its width in its type, so `-1` is
`width - 1` and the element type is known with it. A list already accepts `v[-1]`.
"""


def main() -> None:
    """Ask for the last element of a tuple"""
    pair: tuple[int, str] = (1, "one")
    print(pair[-1])


if __name__ == '__main__':
    main()
