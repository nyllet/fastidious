"""open() has to be opened by a with statement

Nothing closes the file again. c++ would close it when the handle leaves its scope and
python only when the collector gets round to it, and neither is what the author asked
for - which is why python grew the `with` statement in the first place.

**pylint says the same**: `R1732: Consider using 'with' for resource-allocating
operations (consider-using-with)`, which takes this file from 10.00 to 7.50.

The correct form is tests/regression/files/with_open.py.
"""


def main() -> None:
    """Open a file and never close it"""
    handle = open('/etc/passwd', 'r', encoding='utf-8')
    print(handle)


if __name__ == '__main__':
    main()
