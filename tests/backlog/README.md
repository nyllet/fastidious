# The backlog

Every `.py` file here is a program that is **meant** to work and does not yet. Failing
is the expected state; each one's docstring says what it is waiting for.
`tools/status.sh` and `tools/pre-commit.sh` run them and say the moment one starts
passing, the gate failing on it. That is the signal to move it to `tests/regression`
(or to `tests/extensions`, if python cannot produce its expected output).

`negative/` is the same idea the other way round: a program fastidious **accepts today
and should refuse**, where being accepted is the expected state and a refusal is the
news. Its own `README.md` says how one is written, and how a file that is refused
already - but for a reason that is not what it is about - says so.

`tools/pre-commit.sh` prunes this whole directory, both halves, since these files would
fail it by definition.

## This file is an index, not a record

**The argument for each item below lives in the docstring of the test it is about.** A
complaint about a rule belongs beside that rule's test, where whoever changes the rule
will see it; written out here it becomes a second place somebody has to come and keep in
step, and nobody will. So each entry is a line or two and a path.

Three things decide where an item can live, and the first two are why anything is listed
here at all:

- **the program already works**, and the complaint is about the *shape* of the generated
  c++. `status.sh` would see it pass and report it ready for promotion on every run, so
  it cannot be a `.py` here. It goes in the docstring of a test that generates that
  shape, where an `.expected-cpp` pin can show it.
- **the failing program needs a second file that passes on its own**, which `status.sh`
  would likewise report as ready for promotion.
- **the wanted end state is a refusal.** That is what `negative/` is for, and most of
  what this file used to hold is a program there now.

**mypy and pylint set a floor, not a ceiling**: whatever either of them rejects,
fastidious rejects too. That they accept something says only that fastidious *may* accept
it, never that it should - what fastidious accepts has also to generate c++ worth
maintaining, and that rules out a good deal more.

## Open questions about a rule

Each is a `tests/negative/**` file today. The rule is real and its diagnostic is worth
asserting; the entry here is what says the rule is still a question, so that nobody reads
the test as settled.

- **An attribute set on every branch, but never at the top of `__init__`.** Refused, and
  the object always has it - accepting that means definite-assignment analysis.
  `tests/negative/keywords/class/attribute_not_set_in_the_constructor.py`
- **A module level `__name` could have internal linkage** rather than being refused.
  `tests/negative/private_names/private_name_at_module_level.py`
- **A function cannot be declared to return more than an `int`**, there being nowhere on
  a signature to write a c++ width.
  `tests/negative/datatypes/number_wider_than_its_declaration.py`
- **pylint works out a constant that fastidious does not**, asking the question of the
  value where fastidious asks it of the expression.
  `tests/negative/naming/module_level_name_in_lower_case.py`
- **An encoding is required and then never applied**, so the rule keeps a promise it
  cannot. `tests/negative/files/open_with_another_encoding.py`
- **Two names for one container are two containers**, which the rule next door leads
  authors straight to. `tests/negative/datatypes/changing_a_module_level_container.py`

## Differences the generated program keeps

Not rules waiting to be written: places where c++ answers what python does not, and
closing one costs more than it is worth so far.

- **A computed index that turns out negative throws**, where a written-out one counts
  from the end. `tests/regression/data_types/index_from_the_end.py`
- **A pop on a line of its own does not raise on an empty list**, the discarding position
  being a plain member rather than a call that asks first.
  `tests/regression/data_types/pop_answers_the_element.py`
- **Arithmetic that overflows while the program runs** - the fixed-width integer
  difference itself. `tests/regression/data_types/integer_widths.py`
- **An exception escaping `main` aborts** with exit 134 where python exits 1, there being
  no handler. `tests/regression/files/with_open.py`
- **Dividing by a zero only a run knows answers `inf`** or `nan`, where python raises
  ZeroDivisionError. A zero written out is refused.
  `tests/negative/datatypes/division_python_refuses.py`
- **`except IndexError` also catches a key a dict does not have**, both being the
  std::out_of_range that at() throws, where python raises KeyError for the key.
  `tests/regression/keywords/exceptions/pythons_own_exceptions.py`
- **An exception out of a finally block ends the program**, the block running from a
  destructor. A `raise` written there is refused; one from a function it calls is not.
  `tests/negative/keywords/exceptions/raise_in_a_finally_block.py`
- **An int held as a float prints as one**, and a whole float inside a container prints
  without its point: `x: float = 35` is `35.0` and `[1.0, 2.5]` is `[1, 2.5]`, so that an
  int among floats keeps python's spelling.
  `tests/regression/data_types/an_int_among_floats_is_widened.py`

## The shape of the generated c++

The programs work; what is at issue is what they are written as.

- **A number constant whose value is a name is not `constexpr`**, where the str half of
  the same question is decided.
  `tests/regression/hello_worlds/module_level_str_constants.py`
- **A streamed value goes through `std::to_string` for nothing**, `operator<<` formatting
  it perfectly well. `tests/regression/data_types/fstring_format_spec.py`
- **An accumulating loop draws cppcheck's `useStlAlgorithm`**, which the gate makes fatal,
  so a test carrying that shape has to work around it.
  `tests/regression/data_types/sets.py`
- **A str literal handed to a runtime function is wrapped in `std::string(...)`**, which
  only a member called on it needs. `tests/regression/data_types/stripping_a_set_of_characters.py`
- **A module and a class of its name write one header**, which is one file on macOS.
  `tests/regression/hello_worlds/with_modules/main.py`

## Missing features, and gaps in the tests

- **Only one name may be imported per line**, where `from x import a, b` is how most
  python writes it. `tests/regression/hello_worlds/with_modules/main.py`
- **A trailing comment on a `class` or `import` line is refused**, both having nowhere to
  put it in the generated c++. `tests/regression/keywords/trailing_comments.py`
- **Twelve positions on the argc chain are exercised by no test**, which is where the
  next missing override is free to hide.
  `tests/regression/main_function/argv_from_anywhere_in_main.py`
