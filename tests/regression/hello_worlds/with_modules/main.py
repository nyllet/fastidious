"""Importing a function another module declares

fastidious follows the import graph rather than stopping at the file it was given:
`from my_module import greet` names `greet` here, and `my_module.py` is transpiled into
a source and a header of its own beside this one. Only an imported module gets a header;
the root module's own constants stay in its source.

**Only one name may be imported per line.** `from my_module import greet, farewell` is
`syntax error, unexpected COMMA`, where that is how most python writes it. Nothing is
silently wrong, the parse error being immediate, so it is a missing feature rather than
a defect - but it is the shape a reader reaches for first. It cannot be a backlog entry
either: the failing `main.py` needs the module beside it, and that module passes on its
own, so `status.sh` would report *it* as ready for promotion on every run.

**A module and a class of its name write one header.** python spells a module
snake_case and a class PascalCase, so `counter.py` declaring `class Counter` asks for
`include/counter.hpp` and `include/Counter.hpp` - two names differing in nothing but
case, where APFS on macOS and NTFS on windows are case insensitive by default and this
project builds on both. The second file written wins and what it overwrote is gone.
Refusing the program is the wrong answer, that being as ordinary as python gets and
clean to both linters; the header wants somewhere it cannot collide, the way a class's
source already has in `src/classes/`. **It is the import that makes it reachable**,
the root module having no header of its own, which is why it belongs to this test.
"""
from my_module import greet

if __name__ == '__main__':
    MESSAGE = greet("world!") #Use the imported function
    print("hello " + MESSAGE)
