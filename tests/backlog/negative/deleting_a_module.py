"""Deleting a module, refused today for a reason that is not about deleting anything

    del sys    ->    syntax error, unexpected DEL, expecting end of file

**Refused, and not for its own reason.** `del` is not a module level statement at all -
module level takes declarations - so the parser turns the file away before any rule can
look at what is being deleted. In tests/negative this file would be reported as rejected
and would assert nothing, which is why it is here instead, with the message it draws
today pinned beside it as `.expected-wrong-error`.

c++ has no way to make a module stop existing, so this is a permanent refusal once it is
written, not pending work. python is perfectly happy with it - the name is unbound and
the program runs - and mypy --strict and pylint are both content, 10.00/10, so it is
fastidious's own call.

The fix is to let `del` be a module level statement so that it can be refused **as a
deletion**, with a message naming what it is trying to delete. The same message would
then cover `del helper` for a function.

**`del helper` cannot be written as a test at all**, by either road. Inside a function
python rejects it itself - *cannot access local variable 'helper' where it is not
associated with a value* - because deleting a module level name from a function body
needs a `global` statement, which fastidious refuses outright. At module level it draws
the syntax error above, exactly as this does, so one file says everything there is to
say until the grammar changes.

`del x` on a variable and `del obj.attr` on an attribute are refused for their own
reasons and are real negative tests, in tests/negative/keywords/.
"""
import sys

del sys


def main() -> None:
    """Print something that needs no module"""
    print('done')


if __name__ == '__main__':
    main()
