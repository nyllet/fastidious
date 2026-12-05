"""A return that does not match what the function said it answers

**Both directions are checked**, and mypy rejects both as `return-value`:

    def too_little() -> int:   return None    "Incompatible return value type"
    def too_much() -> None:    return 42      "No return value expected"

They get different messages, because they are different mistakes: one answers the wrong
kind of thing, the other answers when nothing was asked for. Unchecked, both reach the
c++ compiler, which complains about a language the author did not write.

**A third shape is refused where mypy is content**: `return None` from a `-> None`
function, which generates the same `return;` a bare return does. The word adds nothing
and reads as though a value could come back. pylint refuses it as `useless-return` at
the end of a function and as `inconsistent-return-statements` where another path falls
off the end; where every path returns None explicitly pylint is content and fastidious
is stricter.

**The check lives in TypeInferenceVisitor, not SemanticValidator**: `return value` has
no type until that pass gives the name one, so a rule asking earlier would answer for a
literal and silently skip every name - the same reason the annotated assignment's check
lives there. It shares `fitsDeclaredType()` with that check rather than carrying a
second copy that could drift.

What is *accepted* is in tests/regression/keywords/return_none_from_an_optional.py:
None from a `-> int | None`, a value from the same, and an int where a float was
declared. The bare return a `-> None` function uses instead is in
tests/regression/keywords/bare_return.py.
"""


def too_little() -> int:
    """Answer None where an int was promised"""
    return None

def too_much() -> None:
    """Answer a value where nothing was promised"""
    return 42

def too_much2() -> None:
    """Answer None where nothing was promised"""
    return None

def too_much3() -> None:
    """Answer a value where nothing was promised"""
    answer = 42.5
    return answer

def main() -> None:
    """Call both"""
    print(too_little())
    too_much()
    too_much2()
    too_much3()

if __name__ == '__main__':
    main()
