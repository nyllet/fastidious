"""A bool prints as 1 or 0, the way c++ does, not as True or False

python prints a bool as True or False. c++ prints it as 1 or 0, and the generated
code is meant to read as c++ rather than as translated python - so fastidious follows
c++ here and deliberately does not reproduce python's spelling.

A scalar bool is not converted at all: 'std::cout << flag' already prints 1, so code
generation leaves it alone rather than wrapping it in a call. Inside a container the
conversion is unavoidable, since c++ cannot print a vector, and there too the element
comes out as 1 or 0 - see fastidious::to_string in usr/include/fastidious/format.hpp.
str() of a bool is the same text, 1 or 0, where python's str(True) is 'True'.

This is why the file lives in tests/extensions: python cannot produce the expected
output, because python would print True. The expected output is checked in instead.
"""

def is_the_answer(number: int) -> bool:
    """Say whether a number is the answer to everything"""
    return number == 42

def main() -> None:
    """Print bools in every position that formats them"""
    flag = True
    print(flag)
    print(False)
    print(f"the flag is {flag}")
    print(is_the_answer(42))
    print(is_the_answer(7))
    flags = [True, False, True]
    print(flags)
    kept = "kept as text: " + str(flag)
    print(kept)
