"""Verify that a module level compile time constant is spelled in upper case

Every module level name is a constant, fastidious having no global variables. What the
spelling reports is *when the value is known*: upper case for one the compiler can work
out, lower case for one only a run can supply. That is README.md's rule applied to a
name - if a decision can be made at compile time, it should be - and it is what the two
c++ spellings are for: an upper case name is generated `constexpr` where its value is
written out and its type can hold one, where a name only a run can supply is `const`
at best.

pylint draws the same line through C0103, which is why a name taking its value from a
call is clean to it and accepted here.

**pylint is stricter than this in every shape it can evaluate, and that gap is open.**
It asks the question of the *value* where fastidious asks it of the expression as
written, so it reaches one through an f-string, a builtin call, and even the body of a
function in the same module:

    greeting = f"hello {NAME}"    accepted here; pylint wants GREETING
    length = len("abc")           accepted here; pylint wants LENGTH
    constant_call = two()         accepted here; pylint wants CONSTANT_CALL

Ten of the twelve shapes measured agree exactly; those three are the ones that do not.

**The f-string shape is not simply a gap**, and it is why this has not been tightened to
match. It is where pylint's answer and the c++ reason for the rule part company: the
upper case spelling exists so the name can be generated `constexpr`, and an f-string
produces a `std::string`, which cannot be one at namespace scope. Following pylint there
would ask for a name that promises what the generated code cannot deliver. The other two
carry no such objection and could be taken the day somebody decides they are wanted.

A module dunder is exempt. PEP 8 asks for `__version__` and `__all__` in lower case,
and `main_function/dunder_before_imports.py` is the file that relies on it.

The expected diagnostic is checked in beside this file.
"""

user = "alicia"

def main() -> None:
    """Greet the user"""
    print(f"hello {user}!")

if __name__ == '__main__':
    main()
