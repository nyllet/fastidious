"""A subscript answers the element, not the container it was read from

`words[0]` is a str where `words` is a list of them. Saying otherwise makes every rule
that asks about the type complain about something the author did not write - a return,
an annotated assignment, a comparison - and makes the generated c++ reach for
`fastidious::to_string` where the value prints on its own.

Each line here asks a question only the element type can answer: returning it from a
`-> str` function, calling a str method on it, adding to it, and doing arithmetic with
a dict's value. A tuple is asked too, where the answer depends on *which* element, so
only an index written out can be answered at all.

Nothing is written out that cppcheck could fold: it reads the generated c++ with
--enable=all and reports a condition it can evaluate, so the index is settled by the
argument count rather than written out.
"""

import sys


def first_word(words: list[str]) -> str:
    """Answer the first word, which a list of str holds"""
    return words[0]


def main() -> None:
    """Read elements out of three containers and use each as what it is"""
    index: int = 0
    if len(sys.argv) == 99:
        index = 1
    words = ["alpha", "beta"]
    print(first_word(words))
    print(words[index] + "!")
    print(words[index].strip())

    scores = {"alpha": 10, "beta": 20}
    print(scores["alpha"] + 5)

    pair = (7, "seven")
    print(pair[0] + 1)
    print(pair[1] + "!")


if __name__ == '__main__':
    main()
