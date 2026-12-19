"""Verify that print()'s end and sep are streamed where python writes them

sep stands between the arguments in place of a space, and end after the last of them in
place of a newline. Either may be a literal or a name, and None is python's default, as
it is c++'s here. An empty one streams nothing at all.
"""


def progress(steps: int) -> None:
    """A line written a piece at a time"""
    for step in range(steps):
        print(step, end=" ")
    print("done")


def main() -> None:
    """exercise each shape"""
    print("a", "b", "c", sep="-")
    print(1, 2, 3, sep="")
    separator = ", "
    print("red", "green", "blue", sep=separator, end=".\n")
    print("no newline", end="")
    print(" until now")
    print("the default", end=None)
    progress(3)
    print(sep=":")


if __name__ == '__main__':
    main()
