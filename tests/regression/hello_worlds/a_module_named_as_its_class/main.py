"""A module and the class it declares, named alike but for their case

python spells a module snake_case and a class PascalCase, so `counter.py` declaring
`class Counter` is as ordinary as python gets. A class's header is named after it and
a module's after the module, which here would be counter.hpp beside Counter.hpp - one
file on macOS and on windows, whose file systems ignore case, so the second written
would replace the first. A module's header has a directory of its own instead, as a
class's source does.
"""
import sys

from counter import Counter
from counter import fresh


def main() -> None:
    """Count with a counter built here, and one the module builds"""
    mine = Counter(len(sys.argv))
    print(mine.step(), mine.step())
    print(fresh().step())


if __name__ == '__main__':
    main()
