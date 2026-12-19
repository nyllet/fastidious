"""startswith given several prefixes at once

`s.startswith(('un', 'in', 'non'))` asks whether any one of them starts the str, which
c++ writes as one `starts_with` per prefix joined by `||` - the test an author would
have written by hand, and stopping at the first that holds just as python does.
`endswith` takes a tuple of suffixes the same way.

The str is read once per prefix, which is why it has to be a name, an attribute or a
literal rather than a call; see
tests/negative/datatypes/startswith_a_tuple_it_cannot_take_apart.py for that and for a
tuple held in a name.
"""


class Word:
    """A word that knows whether it is negated"""

    def __init__(self, text: str) -> None:
        """Remember the word"""
        self.text = text

    def is_negated(self) -> bool:
        """Say whether it carries one of the negating prefixes"""
        return self.text.startswith(('un', 'in', 'non'))


def describe(word: str) -> str:
    """Say what kind of ending a word has"""
    if word.endswith(('ing', 'ed')):
        return word + ' is inflected'
    return word + ' is plain'


def main() -> None:
    """Try a few words"""
    for text in ['undoing', 'incapable', 'running', 'walked', 'plain']:
        if Word(text).is_negated():
            print(text + ' is negated')
        print(describe(text))


if __name__ == '__main__':
    main()
