"""startswith given a tuple it cannot turn into one test per prefix

python takes all three of these. A tuple of prefixes becomes an `||` chain of
`starts_with`, one per prefix written out at the call, so:

- a tuple held in a name cannot be taken apart there yet;
- the str is read once per prefix, which a call would run again each time, so it
  wants a name of its own first;
- a prefix that is not a str is refused one at a time, as a single one is.

The expected diagnostic is checked in beside this file.
"""


def spoken() -> str:
    """Answer a word, as a call that would run once per prefix"""
    return 'undoing'


def main() -> None:
    """Look for prefixes three ways fastidious cannot write"""
    word = 'undoing'
    prefixes = ('un', 're')
    print(word.startswith(prefixes))
    print(spoken().startswith(('un', 're')))
    print(word.endswith(('ing', 5)))


if __name__ == '__main__':
    main()
