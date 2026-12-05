"""A line with nothing but spaces on it

**python accepts this** and always has. **pylint does not**: `C0303: Trailing
whitespace`, which takes this file from 10.00 to 7.50 - so under the standing rule that
where pylint objects fastidious objects, it is refused:

    Trailing whitespace.

It is caught in the lexer's beginning-of-line state, which is the only place that can
tell a line of nothing but spaces from a blank line - the second is ordinary layout and
is accepted.

The offending line holds three spaces and nothing else, and is invisible. **Any editor set to strip
it on save will make this test pass and this file lie about what it checks** - if it
starts being accepted, look at the bytes before looking at the lexer.
"""


def main() -> None:
    """Print something, then leave a line of spaces behind"""
    print("the next line is not empty")
   

if __name__ == "__main__":
    main()
