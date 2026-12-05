"""A class name beginning with a digit

**python refuses this itself**, with a SyntaxError, so it is refused here by the
parser rather than by any naming rule: the diagnostic names the token, not the style.
That is what separates it from its two neighbours, which are about a name python is
perfectly happy with.
"""

class 123MyClass:
    """Name starts with a digit"""
