"""A docstring may quote things, as in the string "__main__" or a "word"

Quoting is the natural way to name a string, a flag or an identifier in prose, so a
docstring has to allow it. The lexer matches everything up to the closing triple
quote rather than everything that is not a quote, and removes exactly the three
delimiters at each end. Stripping by character class instead would eat a quote that
belonged to the text, as in a docstring whose last word is quoted.

A docstring ending in a quote is still out of reach, but that is true of python too:
four quotes in a row are ambiguous there as well.
"""

def describe(flag: str) -> str:
    """Report a flag by name, in "quotes" so it stands out"""
    return "the flag is " + flag

def main() -> None:
    """Print a couple of quoted things"""
    print(describe("verbose"))
    print("a bare \"quoted\" word survives too")

if __name__ == '__main__':
    main()
