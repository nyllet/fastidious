"""Verify that an exception is not raised from another

'raise X from e' keeps e as the cause of X, which python prints along with it.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Raise one exception from another"""
    words = ["one"]
    try:
        print(words[2])
    except IndexError as e:
        raise ValueError("no second word") from e


if __name__ == '__main__':
    main()
