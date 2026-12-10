"""__name__ in the file being run and in one it imports

python calls the file it runs `__main__` and an imported one by its own name. Which
file is which is settled before anything runs, so fastidious writes the name where
`__name__` stood - a literal, joined into the text around it:

    "helper is called " + __name__      "helper is called helper"
"""

from helper import describe


def main() -> None:
    """Ask both modules their names"""
    print(describe())
    print("main is called " + __name__)


if __name__ == '__main__':
    main()
