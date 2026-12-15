"""Verify that an assert outside a function can be checked while compiling

At module level an assert becomes a static_assert, which reads constants only. len()
of a list is known only once the program runs, and there is no run outside a function
for c++ to check it in.

The expected diagnostic is checked in beside this file.
"""
LIMIT = 3
NAMES = ["a", "b"]
assert len(NAMES) == 2


def check(value: int) -> None:
    """Print the value"""
    print(value)



def main() -> None:
    """Check a value"""
    check(LIMIT)


if __name__ == "__main__":
    main()

