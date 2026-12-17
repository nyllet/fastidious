"""Verify that a dedent returns to an indentation some enclosing block has

python raises IndentationError for it, in the words this diagnostic borrows: the
second print stands between the if's block and the function's.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Print two numbers"""
    if len("ab") == 2:
            print(1)
        print(2)


if __name__ == '__main__':
    main()
