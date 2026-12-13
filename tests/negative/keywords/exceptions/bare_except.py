"""Verify that an except clause names what it catches

A bare except catches everything, SystemExit and KeyboardInterrupt included: pylint
says W0702 bare-except. c++ would write it 'catch (...)', which has no object for the
handler to read.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Catch whatever the print throws"""
    try:
        print("one")
    except:
        print("caught")
        raise


if __name__ == '__main__':
    main()
