"""os.remove answers nothing, so there is nothing to bind

`os.remove` returns None, and **mypy says so** - `"remove" does not return a value
(it only ever returns None)`, which is func-returns-value, the same code it reports
for a function of the program's own. So this sits at the floor rather than being
fastidious's own strictness; pylint is the one that is content, scoring 10.00/10,
because it only reports the shape where it can see the function's `return`.

python itself runs it and prints `None`. In c++ the call is a `void` expression, so a
name declared from it would be a variable of no type at all.

The rule is not written for `remove`: it is the one that already refuses a value from
any `-> None` call, which `remove` reaches by being typed None where it is recognised.
"""

import os


def main() -> None:
    """Try to keep what os.remove answered"""
    where = '/tmp/fastidious_remove_into_a_variable.txt'
    with open(where, 'w', encoding='utf-8') as handle:
        handle.write('something to delete\n')
    gone = os.remove(where)
    print(gone)
