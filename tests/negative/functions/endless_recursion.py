"""A function that calls itself with nothing able to stop it

python answers a RecursionError when one of these runs, and the c++ compiler refuses
the generated project outright - *infinite recursion detected* - so the author never
gets as far as running it. Refusing it here says the same thing about the python they
wrote rather than about a function fastidious named.

Three shapes, which are the three roads to the same place: the call alone in the body,
the call after work that cannot stop it, and the call handed back by a return.

**`countdown` is the boundary and is deliberately accepted.** The walk stops at the
first branch, loop or return, because that is where a way out lives - so an ordinary
recursion is untouched, and only a call on the straight line from the first statement
is refused. A call the compiler can still prove endless past that point is left to the
compiler, which is why this rule can be this simple.

**Both linters accept all four**: python is happy to let a program recurse until it
runs out of stack, so this is fastidious's own call on the c++ argument.

The expected diagnostics are checked in beside this file.
"""

import sys


def alone() -> None:
    """Call itself and nothing else"""
    alone()


def after_work() -> None:
    """Print, then call itself"""
    print('about to recurse')
    after_work()


def returned() -> int:
    """Hand back what calling itself answers"""
    return returned()


def countdown(n: int) -> None:
    """Recurse with a way out, which is ordinary and stays accepted"""
    if n == 0:
        return
    print(n)
    countdown(n + -1)


def main() -> None:
    """Run only the one that ends"""
    countdown(len(sys.argv))


if __name__ == '__main__':
    main()
