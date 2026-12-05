"""A line holding nothing but a value

A statement works something out and then drops it, so the line has no effect at all:
removing it would leave the program doing exactly what it does now. A call is the one
shape that can earn a line of its own, which is why `print(x)` is written that way, and
it is the only one accepted here.

**pylint refuses this as W0104 pointless-statement**, so it sits at the floor. The c++
compiler refuses it too, `-Wunused-value` being an error in a generated project - but
that arrives from a language the author never wrote, and only for some of the shapes:
a container built and dropped compiles quietly.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Work out a number and drop it"""
    print('before')
    36809551617
    print('after')


if __name__ == '__main__':
    main()
