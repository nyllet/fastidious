"""strip given something other than one str of characters

python raises TypeError for two of these, in the words fastidious borrows. The third,
`rstrip(None)`, python accepts as the whitespace form, and fastidious asks for that
form to be written as it is rather than spelled with a None that c++ would have to be
told means nothing.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Strip three ways fastidious refuses"""
    text = 'xxhixx'
    print(text.strip('x', 'y'))
    print(text.rstrip(None))
    print(text.strip(3))


if __name__ == '__main__':
    main()
