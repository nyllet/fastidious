"""Verify that a block is indented by four spaces

python accepts any consistent indentation; PEP 8 asks for four spaces, and pylint
reports W0311 bad-indentation for anything else, so fastidious asks for four too.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
  """Print a number"""
  print(1)


if __name__ == '__main__':
    main()
