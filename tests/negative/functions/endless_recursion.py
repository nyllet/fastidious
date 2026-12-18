"""A function that calls itself on every path through it

python answers a RecursionError when one of these runs, and the c++ compiler refuses
the generated project outright - *infinite recursion detected* - so the author never
gets as far as running it. Refusing it here says the same thing about the python they
wrote rather than about a function fastidious named.

A path is followed as the compiler follows it: a loop may run no times, so a call
after one is reached either way, a call on every branch of an if is reached whichever
is taken, and a method reaches itself through `self`. A handler is a way out only
where its try raises something itself, which is how both compilers count one. The
shapes below are the call alone, after other work, handed back by a return, after a
loop, on both branches, in the condition of an if and of a while, in a method and
after a try that raises nothing.

**`countdown`, `halve` and `checked` are the boundary and are deliberately accepted**:
a return before the call, a call on one branch only, or a handler the try can reach,
is a way out, and a recursion with one is ordinary.

**Both linters accept every one of them**: python is happy to let a program recurse
until it runs out of stack, so this is fastidious's own call on the c++ argument.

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


def after_a_loop() -> None:
    """Loop, which can not stop what comes after it, then call itself"""
    for i in range(2):
        print(i)
    after_a_loop()


def on_both_branches(n: int) -> None:
    """Call itself whichever way the if goes"""
    if n > 0:
        on_both_branches(n - 1)
    else:
        on_both_branches(n + 1)


def in_a_condition(n: int) -> bool:
    """Ask itself before deciding anything"""
    if in_a_condition(n):
        return True
    return False


def in_a_loop_condition(n: int) -> int:
    """Ask itself whether to go round"""
    while in_a_loop_condition(n) > 0:
        n -= 1
    return n


def after_a_try(n: int) -> int:
    """Call itself after a try whose handler nothing in it can reach"""
    try:
        print(n)
    except ValueError:
        return 0
    return after_a_try(n)


class Walker:
    """Walks without ever stopping"""

    def __init__(self) -> None:
        """Start at the first step"""
        self.steps = 0

    def walk(self) -> None:
        """Take a step, and another"""
        self.steps += 1
        self.walk()

    def taken(self) -> int:
        """Answer how many steps were taken"""
        return self.steps


def countdown(n: int) -> None:
    """Recurse with a way out, which is ordinary and stays accepted"""
    if n == 0:
        return
    print(n)
    countdown(n + -1)


def halve(n: int) -> int:
    """Recurse on one branch only, which is a way out too"""
    if n > 1:
        return halve(n - 2)
    return n


def checked(n: int) -> int:
    """Call itself after a try whose handler is reached by what it raises"""
    try:
        if n > 0:
            raise ValueError("too big")
    except ValueError:
        return 0
    return checked(n)


def main() -> None:
    """Run only the ones that end"""
    countdown(len(sys.argv))
    print(halve(8), Walker().taken(), checked(1))


if __name__ == '__main__':
    main()
