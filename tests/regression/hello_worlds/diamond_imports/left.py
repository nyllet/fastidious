"""One of the two modules that import the shared one"""

from shared import shout


def from_the_left(text: str) -> str:
    """Announce from the left"""
    return "left says " + shout(text)
