"""Names out of a stdlib module that fastidious has no rule for

Both spellings are here because they are recognised in different places. `from math
import ulp` declares a name, so it is refused at the import, where the module and the
name are both in hand. `import os` binds the module's own name rather than anything
inside it, so `os.ctermid` is recognised where it is written instead.

The two names are deliberately obscure ones, this file staying honest only while
nothing has reason to implement them.

**Kept here rather than in the backlog on purpose**: what it describes is a gap rather
than a rule, but it is the only thing that covers this refusal and pins its wording.

**python runs it**, mypy is clean and pylint scores it 10.00/10.

The expected diagnostics are checked in beside this file.
"""

from math import ulp
import os


def main() -> None:
    """Use both"""
    print(ulp(1.0))
    print(os.ctermid())


if __name__ == '__main__':
    main()
