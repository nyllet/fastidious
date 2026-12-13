"""Verify that a handler catches nothing of a module's

fastidious knows Exception, ValueError and IndexError among python's own, and the
classes the program derives from them. What a module raises has no c++ type it is
known to be thrown as.

The expected diagnostic is checked in beside this file.
"""
import json


def main() -> None:
    """Catch what json raises"""
    try:
        print(json.dumps("one"))
    except json.JSONDecodeError as e:
        print(e)


if __name__ == '__main__':
    main()
