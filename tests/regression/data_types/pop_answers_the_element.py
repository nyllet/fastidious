"""Reading what a list's pop() answered

python's pop() does two things: it takes the last element off the list and it hands that
element back. c++ keeps the two apart - back() reads without removing and pop_back()
removes without answering - so a position that reads the answer goes through the runtime
header, which does both, and takes the list as its argument.

A pop on a line of its own is the same call with the answer left where it falls.
`pop_back()` would say the rest of it, and is undefined behaviour on an empty list,
where python raises IndexError - so the call that asks first is kept, and the empty
list at the end is caught as python catches it.

A list written out on the spot can be popped as well wherever the answer is read: it
lives to the end of the statement and the element is moved out of it before then. With
nothing reading the answer that same list is refused, in
tests/negative/datatypes/pop_nothing_can_observe.py.

**What fastidious wrote is checked in beside this file**, since printing cannot tell a
pop whose answer is thrown away from one whose answer is read.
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
    words.pop()
    try:
        words.pop()
    except IndexError as error:
        print(error)


if __name__ == '__main__':
    main()
