"""A pop nothing can observe

python takes an element off a list and hands it back. Here nothing holds the list and
nothing reads the element, so the line leaves neither behind and does nothing at all.
That is the whole of the refusal, and it is the one
tests/negative/functions/changed_argument_that_is_not_a_name.py rests on as well: work
nothing can read is a mistake whatever the output language.

**Reading the answer makes the same list perfectly good.** One written out on the spot
lives to the end of the statement and the element is moved out of it before then, so
`print(sorted([3, 1, 2]).pop())` is accepted, and
tests/regression/data_types/pop_answers_the_element.py has that shape. What this rule
asks about is the position, not how the list was written.

**python and both linters are content with both lines below**, so this is fastidious's
own call.

The two shapes are the two ways to write a list nothing holds: out in full, and as what
a call answered.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Pop two lists nothing holds, and read neither answer"""
    [1, 2, 3].pop()
    sorted([3, 1, 2]).pop()


if __name__ == '__main__':
    main()
