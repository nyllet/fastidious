"""A function declaring the same parameter name twice

**python refuses this outright** - `SyntaxError: duplicate argument 'name' in function
definition` - so the file is not a program in either language, and the message here is
python's own sentence. That makes it one of the few rules where fastidious is not being
stricter than anything: there is nothing to be stricter than.

The generated c++ would name the same parameter twice in one signature, which the c++
compiler refuses as a redefinition, and neither language has anything to bind the second
one to.

**The symbol table cannot answer this by itself**, which is why it was ever accepted. A
function's parameters are entered into its body's table once the whole function has been
parsed, so a body that gives a parameter a new value has reached that table first and the
name is already there. What is already there is adopted rather than refused - that is
what lets a parameter be rebound at all - and a second parameter of the same name arrives
by the same road. Which list a name came from is the question, and only the list knows.

The expected diagnostic is checked in beside this file.
"""


def greet(name: str, name: str) -> None:
    """Take the same name twice"""
    print(name)


def main() -> None:
    """Call it"""
    greet("a", "b")


if __name__ == '__main__':
    main()
