"""print() standing where a value is wanted

python's `print` answers None, so binding or returning what it gave back is ordinary
python. Lowering turns a print that is a statement into a stream of `<<`, and has
nowhere to put one that is not.

The three positions are an assignment, a return, and an argument to another call. The
last shows the rule is about where the call stands rather than what statement it is in:
the outer print on that line is perfectly good.

**mypy and pylint both accept all three**, so this is fastidious's own call.

The expected diagnostics are checked in beside this file.
"""


def shout() -> None:
    """Return what a print answered"""
    return print('from shout')


def main() -> None:
    """Bind one, pass one, and call the function that returns one"""
    answer = print('bound')
    print(answer)
    print(print('nested'))
    shout()


if __name__ == '__main__':
    main()
