"""Read a str constant of another module in every position that stores one

The dict in `labels.py` also makes this the project whose **only** dict is in an
imported module, and the CMakeLists is written by the root alone - so
`main.expected-cpp` is where `find_package(Boost REQUIRED)` is checked for. Without it
the generated project builds only on a machine that happens to have Boost on the
default include path.
"""

from labels import constructed
from labels import copied
from labels import asked
from labels import held
from labels import keyed
from labels import looked_up
from labels import joined
from labels import only_read
from labels import passed_on
from labels import placed
from labels import returned
from labels import stored

if __name__ == '__main__':
    print(returned())
    print(copied())
    print(held())
    print(joined())
    print(placed())
    print(passed_on())
    print(constructed())
    print(looked_up())
    keyed()
    print(asked())
    stored()
    only_read()
