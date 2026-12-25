"""Importing a function another module declares

fastidious follows the import graph rather than stopping at the file it was given:
`from my_module import greet` names `greet` here, and `my_module.py` is transpiled into
a source and a header of its own beside this one.

**Only one name may be imported per line.** `from my_module import greet, farewell` is
`syntax error, unexpected COMMA`, where that is how most python writes it. Nothing is
silently wrong, the parse error being immediate, so it is a missing feature rather than
a defect - but it is the shape a reader reaches for first. It cannot be a backlog entry
either: the failing `main.py` needs the module beside it, and that module passes on its
own, so `status.sh` would report *it* as ready for promotion on every run.
"""
from my_module import greet

if __name__ == '__main__':
    MESSAGE = greet("world!") #Use the imported function
    print("hello " + MESSAGE)
