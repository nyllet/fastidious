"""strip given the characters to remove

NOT SUPPORTED YET. fastidious rejects this with

    strip() strips whitespace here, and takes nothing to say otherwise. Stripping a
    given set of characters is not implemented yet

The no-argument form works, and is tests/regression/data_types/string_stripping.py.
python's other form takes a string
whose *characters* are each stripped from either end - not the string as a unit, which
is the part that surprises people:

    '  hello  '.strip()        removes whitespace
    'xxhelloxy'.strip('xy')    removes any run of x and y, so 'hello'

`fastidious::strip` in usr/include/fastidious/str.hpp would need a second overload
taking the set, and the three functions would each grow one. The rewrite in
`CallExpr::cloneAsIr()` passes only the receiver today, which is why the argument form
had to be refused out loud: it would otherwise have been dropped silently, and a
program that asked to strip 'xy' would have had its whitespace stripped instead.

`lstrip` and `rstrip` take the same argument and want the same overload.
"""


def trimmed(text: str) -> str:
    """Remove the padding characters from either end"""
    return text.strip('xy')


def main() -> None:
    """Strip a few padded strings"""
    print(trimmed('xxhelloxy'))
    print(trimmed('yyworldxx'))
    print(trimmed('untouched'))


if __name__ == '__main__':
    main()
