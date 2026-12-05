"""Verify that quotes inside a string survive the trip to c++

A single-quoted python string may hold double quotes and vice versa, and either may
escape its own delimiter. Two things have to be right for that to work: the lexer has
to end the string at the correct quote, and code generation has to escape whatever
c++ would otherwise read as the end of its own literal.

**A literal reaches code generation by two roads**, and the f-strings at the end are
the second of them: the text between an f-string's placeholders is written by a
different node from a plain string, so escaping one and not the other leaves
`f'say "hi" to {name}'` ending its c++ literal early - *missing terminating "
character*, about a line the author never wrote. The quote is put before, around and
after a placeholder, since the text on each side of one is a separate node. The last
line carries a format spec as well, which is written as its own literal and is a third
place the text could have been copied out raw.
"""

def main() -> None:
    """Print strings that quote things"""
    print('say "hi"')
    print("it's fine")
    print('it\'s escaped')
    print("a \"quoted\" word")
    print('a', 'b', 'c')
    words = ['a', 'b']
    print(words)
    name = 'world'
    ratio = 0.5
    print(f'say "hi" to {name}')
    print(f'a "quoted" {name} in the middle')
    print(f'"{ratio:.2f}" in quotes')

if __name__ == '__main__':
    main()
