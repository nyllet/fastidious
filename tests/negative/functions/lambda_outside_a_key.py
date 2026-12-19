"""Verify that a lambda anywhere but as a key or a Callable argument is refused

Those are the places that say what the lambda's parameters are: a key is called with the
elements being ordered, and a Callable parameter declares what it calls with. A list
says nothing of the kind.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Keep a lambda in a list"""
    keys = [lambda word: word[0]]
    print(len(keys))


if __name__ == '__main__':
    main()
