"""Rejected: the loop variable itself, used after the loop

**python accepts this**, and it is a common idiom there - after `for i in range(3)` the
name `i` is still bound, to the last value it took. pylint is content too.

fastidious has block scope, and c++ declares the loop variable in the `for` statement,
where it belongs to the loop alone:

    'i' has not been declared

This is the sharper half of for_body_local_escapes.py: a name assigned in the body at
least *looks* local, while the loop variable reads like something the loop was handed.
Both die with the loop here.

A program that needs the value afterwards has to say so, by keeping it in a name
declared before the loop.
"""


def main() -> None:
    """Count, then look at the counter"""
    for i in range(3):
        print(i)
    print(i)


if __name__ == '__main__':
    main()
