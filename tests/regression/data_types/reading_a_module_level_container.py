"""Reading a container the module declares

Module level holds constants, so a container declared there may be read every way a
local one can. tests/negative/datatypes/changing_a_module_level_container.py is the
other half, and this file is what says the rule there refuses changing rather than
naming.

A set is printed through sorted(): python's iteration order over one is not settled
between runs, so printing it directly could not be compared with anything.
"""

NUMBERS = [3, 1, 2]
SEEN = {"alpha", "beta"}
SCORES = {"alpha": 1, "beta": 2}


def main() -> None:
    """Read the three without changing any"""
    print(len(NUMBERS))
    print(NUMBERS[0])
    print(sorted(NUMBERS))
    for value in NUMBERS:
        print(value)
    print(len(SCORES))
    print(SCORES["alpha"])
    for name in SCORES:
        print(name)
    print(len(SEEN))
    print(sorted(SEEN))


if __name__ == '__main__':
    main()
