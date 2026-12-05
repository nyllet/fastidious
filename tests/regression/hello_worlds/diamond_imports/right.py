"""The other module that imports the shared one"""

from shared import shout


def from_the_right(text: str) -> str:
    """Announce from the right"""
    return "right says " + shout(text)
