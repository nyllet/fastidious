"""strip given the characters to remove

python's argument to strip is a string whose *characters* are each stripped from either
end - not the string as a unit, which is the part that surprises people:

    '  hello  '.strip()        removes whitespace
    'xxhelloxy'.strip('xy')    removes any run of x and y, so 'hello'

c++ asks the same question as `find_first_not_of` and `find_last_not_of`, so
`fastidious::strip` in usr/include/fastidious/str.hpp takes the set as a second
argument, and `lstrip` and `rstrip` the same. A str that is nothing but those
characters is stripped down to an empty one.

The no-argument form is tests/regression/data_types/string_stripping.py.

**The two literals stripped here are wrapped in `std::string(...)` for nothing.** A
method called on a literal needs the wrap where it becomes a member - `"ab".starts_with`
does not compile on a `const char*` - but these become a call to a function taking a
`std::string_view`, which a literal converts to as it stands. The wrap builds a string
that is read once and thrown away, and is the first thing a reader of the c++ asks
about.
"""


def trimmed(text: str) -> str:
    """Remove the padding characters from either end"""
    return text.strip('xy')


def main() -> None:
    """Strip a few padded strings"""
    padding = '-='
    print(trimmed('xxhelloxy'))
    print(trimmed('yyworldxx'))
    print(trimmed('untouched'))
    print('[' + trimmed('xyxy') + ']')
    print('-=-title=-='.lstrip(padding))
    print('-=-title=-='.rstrip(padding))


if __name__ == '__main__':
    main()
