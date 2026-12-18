"""str() around what a print is already given

print writes what it is handed as text, so the conversion does nothing - in python as
much as in the c++ it becomes, where a stream writes a number without being asked.

**python runs this and both linters are content** - mypy clean, pylint 10.00/10 - so the
refusal is fastidious's own.

Only a direct argument is asked about. `"n=" + str(count)` is a real conversion, python
having no way to join a str and an int without one - see
`tests/regression/data_types/str_and_repr.py`.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Print a number through a str() that does nothing"""
    count = 2
    print(str(count))


if __name__ == '__main__':
    main()
