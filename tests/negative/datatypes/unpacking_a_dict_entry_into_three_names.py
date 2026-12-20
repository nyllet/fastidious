"""A dict's entry unpacked into three names

`for key, value, extra in scores.items():` asks each entry for three parts, and an
entry is a key and its value. **python rejects it** at runtime, with `ValueError: not
enough values to unpack (expected 3, got 2)`, and mypy while reading, in the words
fastidious borrows: `Need more than 2 values to unpack (3 expected)`. The diagnostic is
checked in beside this file.
"""


def main() -> None:
    """Try to unpack an entry into three names"""
    scores = {"ada": 2}
    for key, value, extra in scores.items():
        print(key, value, extra)


if __name__ == '__main__':
    main()
