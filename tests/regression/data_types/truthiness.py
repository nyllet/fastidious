"""An empty container is false, a full one is true

python's oldest convenience, and the one c++ shares least. c++ converts a number, a
pointer and a bool to bool and nothing else, so `if text:` has to become
`if (!text.empty())` - which is exactly what python means by it, and what a c++
programmer would have written.

**The recognising happens during lowering**, not in the code generator: `cloneAsIr()`
wraps a container condition in a call to `empty()`, built out of ir that codegen
already knows how to print - the same way `len(x)` becomes `x.size()`. `not text` is
the other half and needs no `!` at all, being `text.empty()` on its own. Deciding it
there is what makes it one rule rather than a special case per type in codegen.

It holds for a str, a list, a set and a dict. A tuple is refused instead: its width is
fixed, so python already knows the answer before the program runs, and `std::tuple` has
no `empty()` to ask. So is an object of a class, python calling one true unless it says
otherwise with `__bool__` or `__len__`. Both are in tests/negative/datatypes/.

**pylint is what makes this worth having rather than optional**: `C1802
use-implicit-booleaness-not-len` objects to `if len(values):` and asks for `if values:`,
so the idiom fastidious must accept is the bare one.

Nothing here may be a constant, or cppcheck folds the condition away and reports
`knownConditionTrueFalse`, which fails the suite. Deriving the *values* from the command
line is not enough on its own: `{given}` is a one-element literal whatever `given` holds,
so the container is asked about through a function instead, where its size is not known
to the caller's analysis.
"""

import sys


def describe(text: str) -> str:
    """Say whether a string holds anything"""
    if text:
        return "'" + text + "' has something in it"
    return 'the string is empty'


def count_of(values: list[int]) -> str:
    """Say whether a list holds anything, both ways round"""
    answer = ''
    if values:
        answer = 'the list has something'
    if not values:
        answer = 'the list is empty'
    return answer


def set_report(seen: set[int]) -> str:
    """Say whether a set holds anything"""
    if seen:
        return 'the set has something'
    return 'the set is empty'


def dict_report(ages: dict[str, int]) -> str:
    """Say whether a dict holds anything"""
    if ages:
        return 'the dict has something'
    return 'the dict is empty'


def main() -> None:
    """Ask each container whether it holds anything"""
    given = len(sys.argv)  # 1, but not a constant cppcheck can fold away
    print(describe('hello'))
    print(describe(''))
    filled = [given]
    empty: list[int] = []
    print(count_of(filled))
    print(count_of(empty))
    print(set_report({given}))
    no_set: set[int] = set()
    print(set_report(no_set))
    print(dict_report({'alice': given}))
    no_dict: dict[str, int] = {}
    print(dict_report(no_dict))
    while filled:
        print('draining the list')
        filled.pop()
    print(count_of(filled))


if __name__ == '__main__':
    main()
