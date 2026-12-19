"""Verify that a lambda anywhere but as a key is refused

A key is the one place fastidious can say what the lambda's parameter is, from the
elements being ordered. Anywhere else c++ would need the type a Callable annotation
says, which fastidious does not understand yet.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Keep a lambda in a list"""
    keys = [lambda word: word[0]]
    print(len(keys))


if __name__ == '__main__':
    main()
