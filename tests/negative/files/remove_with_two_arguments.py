"""os.remove deletes one file

`os.remove(path, *, dir_fd=None)` takes its second argument by keyword only, so python
raises `TypeError: remove() takes exactly 1 positional argument (2 given)` when the
line runs. **mypy refuses it without running anything** - `Too many positional
arguments for "remove"` - so this is the floor again; pylint scores it 10.00/10.

fastidious refuses it before lowering, because only the one argument form is
recognised. Without the rule the call would reach the generated c++ as a `remove` of
two arguments that is declared nowhere, and the error would arrive from a language
this program does not mention.
"""

from os import remove


def main() -> None:
    """Try to remove two files at once"""
    remove('/tmp/fastidious_one.txt', '/tmp/fastidious_two.txt')
