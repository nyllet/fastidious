"""A chained comparison whose middle is worked out by a call

python reads `0 <= len(text) < 10` as `0 <= len(text) and len(text) < 10`, with the
call made once. fastidious writes a chain as two comparisons joined by `&&`, which reads
the middle twice: exact for a name, an attribute, an element or arithmetic on those, and
for a call a second call, which may answer something else or do something twice. So the
middle has to be put in a name first.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Ask whether a text is short"""
    text = "abc"
    if 0 <= len(text) < 10:
        print("short")


if __name__ == '__main__':
    main()
