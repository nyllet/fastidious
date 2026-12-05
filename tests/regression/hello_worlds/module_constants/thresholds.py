"""The threshold another module reads, and a function that applies it"""

LIMIT = 10
LABEL = "capped"


def capped(value: int) -> int:
    """Answer the limit when the value has reached it, otherwise the value"""
    if value == LIMIT:
        return LIMIT
    return value
