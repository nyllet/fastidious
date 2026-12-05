# Names that c++ reserves

One file per c++ keyword, each using that keyword as a name. python allows it, c++
does not, so fastidious rejects it rather than generating code that will not compile.
The check lives in `SymbolTable::insert()`, which every declared name passes through,
so a variable is enough to exercise it — a parameter, a function, a class, a loop
variable or an imported name is caught the same way.

Twelve c++ keywords have no file here — and, break, class, continue, else, for, if,
not, or, return, try, while — because python reserves them too. A file using one is
rejected, but by the parser, before the name ever reaches `SymbolTable::insert()`. It
would pass for a reason that has nothing to do with the rule this directory is about.

`case` is not one of them. python reads it as a soft keyword, so `case = 1` declares a
name there and the keyword rule is what refuses it here.

Four of them are named `<keyword>_as_a_name.py` rather than `<keyword>.py`: python has
modules called enum, operator, struct and this, and fastidious rejects a file that
would redefine a stdlib module before it ever looks at the code inside.
