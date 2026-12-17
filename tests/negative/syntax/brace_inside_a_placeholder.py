"""Verify that an f-string placeholder holds a name, an attribute or a call

python accepts any expression there, a dict literal included. fastidious keeps a
placeholder to what reads plainly once it is c++ - name it first.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Print a value looked up in a dict written in the placeholder"""
    print(f"{ {1: 2}[1] }")


if __name__ == '__main__':
    main()
