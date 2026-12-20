"""A tuple unpacked into constants at module level

    WIDTH, HEIGHT = (16, 9)

**python runs it, and mypy and pylint accept it.** A module level name is a constant
here, and each is given a line of its own; unpacking into them is not done yet. The
diagnostic is checked in beside this file.
"""
WIDTH, HEIGHT = (16, 9)


def main() -> None:
    """Print the area"""
    print(WIDTH * HEIGHT)


if __name__ == '__main__':
    main()
