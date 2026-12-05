"""A format spec c++ can read, asking for something the value is not

python's format spec and c++'s were drawn from the same grammar, so both of these are
spelled the same way in either language: `d` asks for a whole number written in base
ten, and a precision says how many digits follow the point. Neither suits the value it
stands beside here.

**python raises ValueError on both**, so this file cannot be run - it stops on its first
line. It raises while running rather than while importing, which is the whole argument
for refusing it here: the same answer, arriving before the program does anything.

mypy and pylint check no format spec at all and are content with both lines, so the
refusal is fastidious's own - with python's own answer behind it.

`tests/regression/data_types/fstring_format_spec.py` is the other side: every spec the
two languages spell the same way, including the one python writes for a whole number
asked for as a float.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Write two specs that do not suit their values"""
    ratio = 1.5
    whole = 3
    print(f"{ratio:d}")
    print(f"{whole:.3}")


if __name__ == '__main__':
    main()
