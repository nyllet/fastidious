# Two leading underscores

Python has no access specifiers: `__pin` is only a convention saying "private",
which python backs up by mangling the name to `_Card__pin`. C++ says the same thing
with an access specifier, and it reserves every name with two leading underscores
for the implementation — so fastidious generates a private member called `pin`
and drops the underscores.

Three things can go wrong with that, one file each:

- **the stripped name is a c++ keyword** (`__char` -> `char`). The generated name
  goes through the same `isCppKeyword()` check as a name written plainly, so all 92
  keywords are covered by construction rather than by 92 more files here.
- **the stripped name collides with another member** (`pin` and `__pin` in one
  class). Python keeps those apart by mangling; collapsing them into one c++ member
  would be a silent wrong answer, so it is an error.
- **the name is not a class member at all** — a local, or a module level name. There
  is nothing for it to be private from, and python mangles nothing there either. Two
  files cover the two scopes. Note this is **not** a rule about what c++ reserves:
  `my__name` and `_Version` are reserved just as surely and are accepted.

The rule for "private" is python's own mangling rule: at least two leading
underscores and at most one trailing one, which is what leaves `__init__` and
`__name__` alone. It lives in `SymbolTable::isPrivateName()`, and the stripping in
`SymbolTable::generatedNameFor()` next to it.
