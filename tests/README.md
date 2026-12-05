# The tests

`regression`, `backlog`, `deviations`, `extensions` and `negative` - every test lives in
exactly one of them, and which one it lives in is what the project is saying about it.

**`CONTRIBUTING.md` explains what each one means and how to choose.**
`backlog/README.md` and `extensions/README.md` go further into the two that need it, and
`backlog/negative/README.md` into the half of the backlog that waits to be refused rather
than waiting to work. `tools/status.sh` reports them all in one pass, failing if any test
is in the wrong one.
