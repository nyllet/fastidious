"""Modules and names imported and never used

**pyflakes and pylint both refuse this**, "imported but unused" and W0611, so it is the
floor rather than fastidious being strict.

Both spellings are here because they bind different names - `import time` binds the
module and `from os import remove` binds the name taken out of it - and the rule has to
ask about whichever one the rest of the module could have read.

The expected diagnostics are checked in beside this file.
"""

import time
from os import remove


def main() -> None:
    """Use neither"""
    print("hello")


if __name__ == '__main__':
    main()
