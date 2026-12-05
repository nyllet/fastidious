"""Reading what a list's pop() answered

python's pop() does two things: it takes the last element off the list and it hands that
element back. c++ keeps the two apart - back() reads without removing and pop_back()
removes without answering - so a position that reads the answer goes through the runtime
header, which does both, and takes the list as its argument.

A pop on a line of its own wants neither half of that. Nothing reads the answer, so there
is nothing a plain member cannot say, and it is pop_back() - which also keeps the runtime
header out of a project that never needed it.

A list written out on the spot can be popped as well wherever the answer is read: it
lives to the end of the statement and the element is moved out of it before then. With
nothing reading the answer that same list is refused, in
tests/negative/datatypes/pop_nothing_can_observe.py.

**The discarding position does not raise on an empty list, and that is what the plain
member costs.** A pop whose answer is read asks `fastidious::pop` or
`fastidious::pop_front` first, and those throw what python raises for; `pop_back()` and
`erase(begin())` are undefined behaviour instead. Measured both ways:

    empty while compiling     the build FAILS - array subscript -1 is outside array
                              bounds [-Werror=array-bounds]
    empty only when it runs   the program printed -1 for len() and exited 0, where
                              python raises IndexError and exits 1

The second is the one that matters, and -1 is not a value to rely on: the behaviour is
undefined, so that is what one compiler at one optimisation level did with a size
decremented past zero. Closing it means a call in the discarding position as well, which
is exactly what the plain member is preferred over - a trade rather than an oversight.

**The two spellings are here because printing cannot tell them apart.** A pop whose
answer is thrown away prints exactly what the other kind would, so what fastidious wrote
is checked in beside this file, and that is the half testing the line that discards.
"""


def main() -> None:
    """Pop in each position, from a name and from a list written out"""
    values = [1, 2, 3, 4]
    got = values.pop()
    print(got)
    print(values.pop())
    values.pop()
    print(values)
    words = ["alpha", "beta"]
    last = words.pop()
    print(last)
    print(words)
    print(sorted([3, 1, 2]).pop())
    spare = [5, 6].pop()
    print(spare)


if __name__ == '__main__':
    main()
