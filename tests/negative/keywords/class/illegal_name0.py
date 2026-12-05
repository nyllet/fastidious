"""A class name with an underscore inside it

**pylint refuses it**: `C0103 invalid-name`, "Class name "Hello_World" doesn't conform
to PascalCase naming style", so this is the floor rather than a rule of fastidious's
own - and the message here says PascalCase for the same reason pylint does. It is the
word an author can look up, where spelling the two halves out ("a capital or an
underscore first, letters and digits after") describes the rule without naming it.

tests/negative/keywords/class/illegal_name2.py is the other way of failing the same
rule, a lower case first letter, and carries the same sentence.

A leading underscore is accepted - `_Leading` is clean to pylint too - and so is a name
in capitals. What is refused is an underscore anywhere after the first character.
"""

class Hello_World:
    """Underscored are not allowed"""
