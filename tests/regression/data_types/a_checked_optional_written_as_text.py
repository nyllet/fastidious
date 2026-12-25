"""Checked optionals made into text, concatenated, put in an f-string and printed

Once checked, an optional is used as the value it holds, and that value is made into
text as it would be on its own: an int through std::to_string, a float through the
runtime header that writes 2.0 as python does, a list as python lists one. Left as
the bare value, an int added to a str literal would be pointer arithmetic on the
literal, and the float would lose its '.0'.
"""
import sys


def describe(skipped: int | None, ratio: float | None, name: str | None, items: list[int] | None) -> None:
    """Say what each holds, three ways"""
    if skipped is not None and ratio is not None and name is not None and items is not None:
        print('skipped ' + str(skipped), 'ratio ' + str(ratio), 'name ' + str(name), 'items ' + str(items))
        print(f'{skipped} {ratio} {name} {items}')
        print(skipped, ratio, name, items)
    else:
        print('something is missing')


def main() -> None:
    """Describe what holds everything, and what holds nothing"""
    count = len(sys.argv)
    describe(count + 2, count + 1.0, 'knight', [count, count + 1])
    describe(None, None, None, None)


if __name__ == '__main__':
    main()
