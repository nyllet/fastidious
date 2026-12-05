"""What os.remove answered cannot be printed

python writes the word `None` here and exits 0, but **mypy rejects it** -
`"remove" does not return a value (it only ever returns None)`, func-returns-value,
the same code as the assignment form. pylint scores it 10.00/10.

c++ has no value to stream for a call that returns `void`, so streaming one is not a
program at all - the same reason a literal `None` cannot be printed, one step along.

The rule reaches every `-> None` call rather than `remove` alone: a function of the
program's own is refused in the same words. **mypy refuses that shape too**, so the
rule sits at the floor rather than being fastidious's own invention.
"""

from os import remove


def main() -> None:
    """Try to print what os.remove answered"""
    where = '/tmp/fastidious_remove_that_is_printed.txt'
    with open(where, 'w', encoding='utf-8') as handle:
        handle.write('something to delete\n')
    print(remove(where))
