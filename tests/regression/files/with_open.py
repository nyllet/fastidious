"""Read a file with a with statement

`with` becomes a plain scope in the generated c++, because that is all it takes: the
`std::ifstream`'s destructor closes the file however the block is left, an exception
included, which is exactly the guarantee `__exit__` gives here. There is no try/catch,
and there is nothing for one to do.

The one thing the generated code has to say out loud is the failure: python raises
`FileNotFoundError` where a stream merely sets failbit and reads nothing, so an
explicit `if (!handle) { throw ... }` follows the declaration.

**The file this reads is one it writes itself**, and that is the point of `write_sample`
rather than an accident. Reading something the machine happens to provide - /etc/passwd
was the obvious candidate - asks three questions this test has no business asking: that
the file is there at all, that it can be read, and that every byte of it decodes as
utf-8. The last is the one that bites: `encoding='utf-8'` makes python validate, where
the generated `std::ifstream` reads bytes and never decodes, so a single account whose
name carries a latin-1 byte would fail this test for a reason that has nothing to do
with `with`.

What the lines say does not matter, only that both languages agree about them. The test
deliberately asks nothing about the end of a line: python's `for line in f` keeps the
trailing newline and `std::getline` strips it, which
tests/extensions/file_lines_lose_the_newline.py documents.

**What a missing file costs is the exit code, and that is open.** An exception escaping
`main` reaches `std::terminate` and aborts - exit 134, with a message from the runtime -
where python prints a traceback and exits 1. `with open('nope.txt', encoding='utf-8')`
is the likeliest way a correct program fails, a missing file being ordinary where a
missing dict key is a bug, so it is the difference a user is most likely to meet first.

The closer translation is a handler in main, and what stops it is the shape: emitted
around every `main` it wraps a hello world that cannot throw at all, which is not what
anyone would write by hand. The right version emits it **only where something in main
can throw**, which the ir can answer the way `isUsingCommandLineArguments()` is answered
- a property carried up from the statement that has it - so the machinery exists. Until
then cppcheck's `throwInEntryPoint` is suppressed for generated projects in
tools/pre-commit.sh, it being drawn by anything reachable from main that can throw, and
cppcheck follows calls.

The trailing comments on the `with` and the `for` are here rather than in
trailing_comments.py, which has no file to open and so cannot write a `with` at all.
"""

import os


def write_sample(name: str) -> None:
    """Write the few lines this test then reads back"""
    with open(name, 'w', encoding='utf-8') as handle:
        handle.write('root:x:0:0:the superuser:/root:/bin/sh\n')
        handle.write('daemon:x:1:1:a system account:/usr/sbin:/usr/sbin/nologin\n')
        handle.write('nobody:x:65534:65534:another one:/nonexistent:/usr/sbin/nologin\n')


def count_lines(name: str) -> int:
    """Count the lines of a file, and the ones that mention root"""
    lines = 0
    hits = 0
    with open(name, 'r', encoding='utf-8') as handle:  # closed by leaving the block
        for line in handle:  # a line at a time, without its newline
            if 'root' in line:
                hits = hits + 1
            lines = lines + 1
    return lines * 1000 + hits


def mentioned_in(name: str, wanted: str) -> str:
    """Say whether any line of a file holds a word"""
    answer = 'no line of ' + name + ' mentions ' + wanted
    with open(name, 'r', encoding='utf-8') as handle:
        for line in handle:
            if wanted in line:
                answer = 'a line of ' + name + ' mentions ' + wanted
                break
    return answer


def main() -> None:
    """Write a file, read it back, and say what was in it"""
    where = '/tmp/fastidious_with_open.txt'
    write_sample(where)
    print(count_lines(where))
    print(mentioned_in(where, 'root'))
    print(mentioned_in(where, 'a name no account has'))
    os.remove(where)


if __name__ == '__main__':
    main()
