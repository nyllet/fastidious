"""Constants for another module to import

A module of nothing but constants and one function, so that the importer below has
something whose type it cannot work out for itself.
"""

LABEL = "capped"
LIMIT = 10


def doubled(value: int) -> int:
    """Answer twice what it is given"""
    return value + value
