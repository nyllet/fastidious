"""A member reached through a call that answers nothing

`values.append(8)` changes the list and answers None, so there is nothing for `.count`
to be a member of. **python raises AttributeError on NoneType and mypy reports that the
call does not return a value**, so this sits at the floor; pylint is content with it,
having no type to ask.

The generated c++ is *invalid use of 'void'*, which names a type the author never wrote.

Three of python's container methods answer None and fastidious types them that way -
`append` on a list, `add` and `discard` on a set - which is what makes the question
askable at all. **`pop` is deliberately not among them**: python answers the element where the
`pop_back` it lowers to answers void, so the two disagree and that one has a rule of its
own rather than a shared type - a position that reads the answer goes through the
runtime header instead. tests/regression/data_types/pop_answers_the_element.py.

**The answer being bound is the same question one step along** and is reported by the
sibling rule instead, which is why this file only reaches *through* the call.

The check lives in TypeInferenceVisitor rather than beside the one for a declared
function: a container's method is only typed once its receiver is, and the receiver has
no type until that pass.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Reach a member through each of the three calls that answer nothing"""
    values = [1, 2, 3]
    seen = {1, 2}
    print(values.append(8).count)
    print(seen.add(3).count)
    print(seen.discard(1).count)


if __name__ == '__main__':
    main()
