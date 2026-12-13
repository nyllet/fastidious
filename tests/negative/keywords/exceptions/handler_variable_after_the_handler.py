"""Verify that the object a handler caught is not read after it

python deletes the name at the end of the handler, so reading it afterwards raises
NameError. In c++ it is the parameter of the catch, and belongs to the handler alone
as the name does here.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Read the exception after the handler"""
    words = ["one"]
    try:
        print(words[2])
    except IndexError as e:
        print("caught")
    print(e)


if __name__ == '__main__':
    main()
