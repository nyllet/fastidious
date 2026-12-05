"""open() given a number instead of a name

**python accepts this**, and it is not a typo there: an int is taken as an already-open
file descriptor, and `closefd` says whether to close it again. 5 is stdin on nothing in
particular, so the program below is only meaningful as a shape.

fastidious refuses it on purpose. A c++ stream is opened from a name; a descriptor is a
POSIX thing with no place in the portable subset fastidious generates, and reading one
would mean a different construction from the one every other `with open(...)` uses. The
message says what was expected instead:

    open() needs the name of a file, and this one is a 'int'

The check is in TypeInferenceVisitor rather than in SemanticValidator, since an
unannotated name has no type until that pass gives it one.
"""


def main() -> None:
    """Open a file descriptor rather than a file"""
    with open(5, encoding='utf-8') as handle:
        for line in handle:
            print(line)


if __name__ == '__main__':
    main()
