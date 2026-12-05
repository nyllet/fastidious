"""Verify that an else clause on a loop is rejected even when there is a break

The else runs only when the loop ended without hitting the break, and c++ has no
spelling for that, so fastidious refuses it rather than translating it badly.

**pylint scores this file 10.00/10**, unlike the one without a break - the else here
is doing something - so this half is fastidious's own call, argued on the generated
c++ rather than borrowed from a linter.
tests/negative/keywords/for_else_without_break.py is that other half, and it carries a
different message for that reason.

Everything above the else has to be something fastidious already accepts, or the file
stops short of the rule this test is named for and passes for the wrong reason.
"""

def looping_with_an_else_clause() -> None:
    """Useful else on loop, but still not translatable"""
    for i in range(3):
        print(i)
        if i == 3:
            break
    else:
        print("Loop completed!")

def main() -> None:
    """The main function"""
    looping_with_an_else_clause()

if __name__ == '__main__':
    main()
