"""A docstring with nothing in it

**python accepts this** - a docstring is just a string expression there, and an empty
one is a perfectly good string. fastidious requires it to say something:

    empty docstring found. please add a descriptive comment

A docstring of nothing but spaces is refused the same way: the lexer strips the
whitespace between the quotes before asking whether anything is left, so `\"\"\"   \"\"\"`
and `\"\"\"\"\"\"` get the same message rather than one passing on a technicality.

fastidious requires a docstring on every module and every public function - one of the
differences README.md lists - and a required docstring that may be empty would be a
rule that asks for nothing.
"""

def undocumented_function() -> None:
    """   """
    print("the docstring above says nothing")

def main() -> None:
    """"""
    print("the docstring above says nothing")
    undocumented_function()

if __name__ == '__main__':
    main()
