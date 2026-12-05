"""A docstring whose text ends in a backslash does not close, and python says so.

python reads the backslash as escaping the first of the three quotes that follow it,
leaving two, which close nothing - so this file is a syntax error rather than a module
with a docstring, and every line of it is still inside the string. It is deliberately
not valid python: running it answers "unterminated triple-quoted string literal".

The rule is about the run of backslashes, not about one: an odd number escapes a quote
and an even number escapes only itself, which is what
tests/regression/data_types/docstring_with_backslashes.py has on the accepting side.

The lexer is where this is decided. A pattern that reads the body as "a non-quote, or a
quote and a non-quote" closes at the first bare delimiter and never sees the backslash,
which is how a file python refuses was once accepted here.

This last line ends on a backslash, immediately before the delimiter: \"""
