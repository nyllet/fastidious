# Where fastidious means something python does not

fastidious is a subset of python in almost every respect, but not quite all of one.
In a few places it and python disagree - either because c++ has something python has
no way to say, or because the same code means something different here. This
directory holds those, one file per case.

**The dividing line, and it is a mechanical one: can `python3 <file>` produce the
expected output?** If yes, the file belongs in `tests/regression` (or in
`tests/deviations`, if only its *token stream* differs). If no - because python
refuses to run it, or runs it and does something else - it belongs here, and its
expected output is checked in.

Two shapes live here so far:

- **python cannot say it at all.** `function_overloading.py`: c++ has overloading and
  python does not, so `mypy --strict` reports `no-redef` and running the file raises,
  because the second `def` shadowed the first.
- **python says it and means something else.** `main_without_name_guard.py`: a
  function named `main` is the entry point here, as it is in c++, so the
  `if __name__` ceremony is not required. python accepts the file happily, lints it
  happily, and prints nothing, because nothing ever calls `main`.

They are ordinary tests in every way but two, and both follow from that disagreement:

- **the python linters are skipped.** `mypy --strict` reports `no-redef` for an
  overload and always will, so running it here would only ever produce noise.
  `tools/pre-commit.sh` skips mypy, pyflakes3 and pylint for this directory. Some
  files here would lint cleanly; the rule is uniform rather than per-file, because
  a category you have to think about is a category people get wrong.
- **the expected output is checked in**, as `<name>.expected`, instead of being
  produced by `python3 <name>.py` - which is the whole point: python would print
  something else, or nothing, or raise.

Everything else still applies: the token stream is still compared against CPython's
(these files are valid python *syntax*, only not valid python *semantics*), the file
is still transpiled under valgrind, the generated project is still built, and
cppcheck is still run over it.

**This is not the place for something that merely does not work yet** - that is
`tests/backlog`. A file belongs here only once fastidious really does accept it and
the generated c++ really does produce the checked-in output.
