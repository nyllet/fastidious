"""Verify that write() is refused without the text to write

python raises TypeError for a write() given nothing, and mypy says 'Missing positional
argument "s" in call to "write"'.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Write nothing"""
    with open("notes.txt", "w", encoding="utf-8") as handle:
        handle.write()


if __name__ == '__main__':
    main()
