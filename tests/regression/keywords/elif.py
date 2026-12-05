"""Verify that elif is handled properly

An elif is another if standing where the else would be, which is exactly what
'else if' means in c++ - so the translation is the nesting itself, and it needs no ir
node of its own. The chain is built while parsing and printed inline.
"""

def classify(number: int) -> None:
    """Name a small number, falling through to a catch-all"""
    if number == 1:
        print("one")
    elif number == 2:
        print("two")
    elif number == 3:
        print("three")
    else:
        print("many")

def describe(number: int) -> None:
    """An elif chain with no else at the end, so some numbers say nothing"""
    if number == 0:
        print("zero")
    elif number == 1:
        print("one")

def label(number: int) -> None:
    """Each branch declares its own local, since each opens its own scope"""
    if number == 1:
        word = "single"
        print(f"{number} is {word}")
    elif number == 2:
        word = "double"
        print(f"{number} is {word}")
    else:
        word = "plenty"
        print(f"{number} is {word}")

def main() -> None:
    """walk every branch of each shape"""
    classify(1)
    classify(2)
    classify(3)
    classify(9)
    describe(0)
    describe(1)
    describe(7)
    label(1)
    label(2)
    label(5)


if __name__ == '__main__':
    main()
