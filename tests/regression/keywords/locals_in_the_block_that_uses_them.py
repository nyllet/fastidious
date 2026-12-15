"""Locals that stay where they are declared, although a smaller block uses them

A local read only inside one smaller block is refused, to be declared there instead.
These are the shapes that are not: a loop body would build the value every turn, two
branches are two blocks, a value worked out by a call could be worked out differently
or not at all once moved, a read in the declaring block keeps it there, and a loop on
the way down stops it as surely as one around the only use.
"""
import sys


def in_a_loop(words: list[str]) -> None:
    """Read only inside a loop"""
    suffix = "!"
    for word in words:
        print(word + suffix)


def two_branches(arguments: list[str]) -> None:
    """Read in both branches of an if"""
    message = "hello"
    if len(arguments) < 5:
        print(message)
    else:
        print(message + "?")


def from_a_call(arguments: list[str]) -> None:
    """Worked out by a call"""
    count = len(arguments)
    if count > 0:
        print(count)


def read_here_too(arguments: list[str]) -> None:
    """Read in the block that declares it, as well as further in"""
    limit = 3
    if limit > len(arguments):
        print(limit)


def deeper(arguments: list[str]) -> None:
    """Read only in an if inside a loop"""
    label = "x"
    for argument in arguments:
        if argument:
            print(label)


def main() -> None:
    """Call each of them"""
    in_a_loop(["a"])
    two_branches(sys.argv)
    from_a_call(sys.argv)
    read_here_too(sys.argv)
    deeper(sys.argv)


if __name__ == '__main__':
    main()
