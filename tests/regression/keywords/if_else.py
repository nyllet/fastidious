"""Verify that an if with an else branch is handled properly

Both branches open a scope of their own, so each gets its own symbol table and may
declare its own locals. Note that fastidious uses block scope, so a name declared in
a branch does not outlive it - see
tests/negative/keywords/if_else_branch_local_escapes.py.
"""

def classify(number: int) -> None:
    """Say whether a number is the one we are looking for"""
    if number == 2:
        verdict = "the one"
        print(f"{number} is {verdict}")
    else:
        verdict = "not the one"
        print(f"{number} is {verdict}")

def nested(number: int, loud: bool) -> None:
    """An if inside an if, each with its own else"""
    if number == 0:
        if loud:
            print("ZERO")
        else:
            print("zero")
    else:
        for i in range(number):
            if i == 2:
                break
            print(f"counting {i}")

def quiet(number: int) -> None:
    """An else branch that deliberately does nothing"""
    if number == 1:
        print("one")
    else:
        pass

def main() -> None:
    """exercise each shape"""
    classify(1)
    classify(2)
    nested(0, True)
    nested(0, False)
    nested(4, True)
    quiet(1)
    quiet(2)


if __name__ == '__main__':
    main()
