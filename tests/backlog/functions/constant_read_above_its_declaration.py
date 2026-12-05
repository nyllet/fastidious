"""A module constant read by a function written above it

python resolves a module level name when the function runs rather than where it is
written, so a constant declared below its reader is ordinary python: `python3` prints
10, mypy --strict is clean and pylint scores it 10.00/10.

The generated c++ puts the constant where the python declares it, which is below the
function that reads it:

    void show();                           the declaration a function gets
    void show() { std::cout << LIMIT; }    'LIMIT' was not declared in this scope
    inline constexpr auto LIMIT = 10;

**A function already has the answer.** Every module function is declared above the
definitions, which is what makes a call to one written below work, and a constant wants
the same: the name above and the value where it stands, or the whole `inline constexpr`
hoisted, which is what that spelling allows.

**The rule about a local read before its assignment deliberately leaves this alone**,
and the two are not the same question: a local is read in the order it is written and a
module name is not, so refusing this one would refuse a program both linters accept.
Until a declaration is written out, only the c++ compiler catches it.
"""


def show() -> None:
    """Read a constant declared below this function"""
    print(LIMIT)


LIMIT = 10


def main() -> None:
    """Call the reader"""
    show()


if __name__ == '__main__':
    main()
