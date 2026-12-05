"""A method's name standing anywhere but in front of its arguments

`function_used_as_a_value.py` covers a function the module declares and
`builtin_used_as_a_value.py` a builtin. This is the third road: a method, which
reaches code generation through a member access whose attribute nothing else looks at,
so neither of those rules could see it.

Without this it becomes a pointer to member - *cannot convert 'Counter::doubled' from
type 'int (Counter::)()' to type 'int'* - about a c++ construct the author never asked
for.

Both ways of reaching one are here, through `self` inside the class and through an
object outside it, because they are different expressions and a rule written for one
would silently not apply to the other.

**mypy refuses the returned one** as an incompatible return value and is content with
printing a method, which python runs and writes as `<bound method ...>`; pylint scores
the file 10.00/10. So this is largely fastidious's own call, on the c++ argument that
the other two rules rest on.

The expected diagnostics are checked in beside this file.
"""


class Counter:
    """A counter that can double its total"""

    def __init__(self, total: int) -> None:
        """Start at the total given"""
        self.total = total

    def doubled(self) -> int:
        """Answer twice the total"""
        return self.total * 2

    def reported(self) -> int:
        """Answer the method rather than what it answers"""
        return self.doubled


def main() -> None:
    """Reach a method without calling it, from inside and from outside"""
    counter = Counter(21)
    print(counter.reported())
    print(counter.doubled)


if __name__ == '__main__':
    main()
