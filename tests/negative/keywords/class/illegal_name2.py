"""A class name beginning with a lower case letter

**pylint refuses it**: `C0103 invalid-name`, "Class name "myClass" doesn't conform to
PascalCase naming style", so this is the floor rather than a rule of fastidious's own.

tests/negative/keywords/class/illegal_name0.py is the other way of failing the same
rule, an underscore inside the name, and carries the same sentence.
"""

class myClass:
    """Name must start with underscore or uppercase letter"""
