"""A second name for a str or a container, as a const reference where that is safe

python binds a second name to the same object. c++ copies it, which is the safe
reading where either name changes: a reference into a list that grows points at what
the list has moved away from. Where neither name changes anywhere in the function,
and neither is bound again, 'const auto&' says the same for less, which is what
clang-tidy's performance-unnecessary-copy-initialization asks of the generated code.

A number is always copied, costing nothing.

The declarations are the subject, so the generated c++ is pinned beside this file.
"""
import sys


def first_of(words: list[str]) -> str:
    """Name the first word of a list nothing changes"""
    first = words[0]
    return first + "!"


def kept_while_growing(names: list[str]) -> None:
    """Name an element of a list that grows afterwards, which has to be a copy"""
    kept = names[0]
    names.append("zed")
    print(kept, len(names))


def main() -> None:
    """Name things that stay put, and things that do not"""
    arguments = sys.argv
    program = arguments[0]
    print(len(arguments))
    if program:
        print("the program has a name")
    words = ["alpha", "beta"]
    print(first_of(words))
    others = ["gamma"]
    kept_while_growing(others)


if __name__ == '__main__':
    main()
