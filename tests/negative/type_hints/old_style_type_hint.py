"""Old style type hints are deprecated

An annotation says the same thing, so that is what the diagnostic asks for.
"""

def main() -> None:
    """Give a type hint the old way"""
    x = 0 # type: int
    print(x)

if __name__ == '__main__':
    main()
