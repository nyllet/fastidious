"""Walking a list of optionals, which is what replaces printing one

A container of optionals cannot be printed whole - there is no check that could speak
for every element at once, and a c++ program writing the word `None` would be claiming
to have something. What python says with `[1, None]` is said here by walking the list
and asking each element in turn, which is also what the generated c++ reads as:

    for (const auto& value : values) {
      if (!value.has_value()) { ... } else { ... value.value() ... }
    }

So the rule costs a loop and buys an absent value that cannot be read by accident.
`tests/negative/datatypes/printing_a_container_of_optionals.py` is the refusal this
test is the answer to.

Both elements are reached through `len(sys.argv)` so that neither is a constant
cppcheck can fold away, and the list deliberately holds one of each so that both arms
of the check run.
"""

import sys


def lookup(wanted: int) -> int | None:
    """Answer the number when it is the one we know, and None when it is not"""
    if wanted == 1:
        return wanted
    return None


def main() -> None:
    """Print each element once it has been checked"""
    found = lookup(len(sys.argv))
    missing = lookup(len(sys.argv) + 1)
    values: list[int | None] = [found, missing]
    for value in values:
        if value is None:
            print('nothing')
        else:
            print(value)


if __name__ == '__main__':
    main()
