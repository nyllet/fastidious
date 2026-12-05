"""An else on a loop that holds no break, which runs whatever the loop does

**pylint refuses this one, so it is the floor rather than a decision of fastidious's**:
W0120 useless-else-on-loop, "Else clause on loop without a break statement, remove the
else and de-indent all the code inside it", which takes the file to 8.75/10. The
message here says the same thing, because there is nothing else to say: with no break
to skip it, the else runs every time the loop ends, so it is an indented block that
could be written after the loop.

**That is why this one does not mention c++ at all.** Generating it would be easy -
the statements would simply follow the loop - and the reason to refuse it is that the
python says something it does not mean.
tests/negative/keywords/for_else_with_break.py is the other half, where the else
really does say something c++ has no spelling for, and that message is different.
"""

def looping_with_an_else_clause() -> None:
    """Useless else on loop"""
    for i in range(3):
        print(i)
    else:
        print("Loop completed!")


def main() -> None:
    """The main function"""
    looping_with_an_else_clause()

if __name__ == '__main__':
    main()
