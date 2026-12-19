"""Verify that nonlocal at module level is refused, in python's words

There is no function around a module for the name to belong to. python refuses it as a
SyntaxError.

The expected diagnostic is checked in beside this file.
"""

nonlocal total
