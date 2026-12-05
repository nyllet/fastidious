"""Show where the fastidious token stream deliberately differs from CPython's

fastidious treats a comment as a statement: it is carried over into the generated
c++ and it has to be indented properly, neither of which python requires. Two
differences from CPython's tokenizer follow from that, and both are intended:

1. the newline ending a comment-only line is NEWLINE here, where CPython emits NL,
   because the line is a statement rather than a blank continuation
2. a comment written where a block ends belongs to the block it is indented into,
   so DEDENT is emitted after it rather than before it

This file is therefore expected to differ from 'python3 tools/tokenizer.py', which
is why it lives in tests/deviations: tools/pre-commit.sh skips the token stream
comparison for that directory and checks everything else as usual. The program
itself is perfectly ordinary and prints the same thing python does.
"""

class Greeter:
    """Greet whoever is asked for"""

    def __init__(self, punctuation: str):
        self.punctuation = punctuation

    def hello(self, name: str) -> str:
        """Build the greeting"""
        # a comment on a line of its own: NEWLINE here, NL in CPython
        return "hello " + name + self.punctuation

    # a comment between two methods, written where the previous block ends:
    # DEDENT comes after these lines here, and before them in CPython
    def goodbye(self, name: str) -> str:
        """Build the farewell"""
        return "goodbye " + name + self.punctuation

def main() -> None:
    """Show that the comments change nothing about the behaviour"""
    greeter = Greeter("!")
    print(greeter.hello("world"))
    print(greeter.goodbye("world"))

if __name__ == '__main__':
    main()
