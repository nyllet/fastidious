# Negative tests that do not hold yet

Every `.py` here is a program fastidious **accepts today and should refuse**. Being
accepted is the expected state; the news is the day `fastidious` turns one away, which
is the signal to move it into `tests/negative/**` - with an `.expected-error` pin, since
by then there is a diagnostic worth asserting.

It is the mirror of the directory above. There, a file is meant to work and does not
yet, and passing is the news. Here, a file is meant to be refused and is not yet, and
being refused is the news.

`tools/status.sh` runs `fastidious` over each and says which have started being
refused. `tools/pre-commit.sh` prunes the whole of `tests/backlog`, so nothing here is
linted, built or run by the gate - a file that is accepted on purpose would fail it by
definition, exactly as a backlog program does.

## Why neither directory next door will hold these

In `tests/negative` a file here would be reported as **wrongly accepted** and the suite
would go red, which is a false alarm rather than a finding: nobody has written the rule.

In `tests/backlog` it transpiles, builds and agrees with python, so `status.sh` would
report it **ready for promotion** on every run - and the day the rule arrives, it would
start failing and look like a regression.

So the thing a file here needs is its own category, and that is all this directory is.

## A file refused today for the wrong reason

A few of these are refused already, and not for the reason they are about. `del sys` at
module level draws `syntax error, unexpected DEL, expecting end of file`, because `del`
is not a module level statement at all rather than because deleting a module is refused.
In `tests/negative` such a file would pass and assert nothing.

Such a file carries `<name>.expected-wrong-error` beside it, holding the diagnostic it
draws **today**. It counts as still waiting while `fastidious` prints exactly that, and
as news the moment it prints anything else. Nothing in it is a guess: it is a capture of
what is said now, not a wish about what should be said. A file with no such pin is one
that is accepted today, where any refusal at all is the news.

Both kinds move to `tests/negative/**` together, the pin being replaced by the
`.expected-error` that asserts the real message.

## Writing one

- **One shape per file, and nothing else fastidious would refuse.** The whole file is
  accepted today, so the day it is not, the diagnostic can only be about its subject.
  That is the same isolation a negative test is held to, asked the other way round.
- **Measure before writing the docstring.** Several of these were README entries whose
  examples had quietly stopped being accepted, each refused by some later rule with a
  better message than the one being asked for.
- **Say where the floor stands.** Some of these are things pylint already rejects, which
  makes them the floor rather than fastidious's own call; the rest python, `mypy
  --strict` and pylint are all content with, and the argument has to be made from the
  generated c++.
- **Say what it would cost.** A refusal that wants a whole new pass is worth knowing
  about before somebody starts.
