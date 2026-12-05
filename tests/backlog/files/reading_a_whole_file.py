"""Reading a whole file into one str

NOT SUPPORTED YET. fastidious rejects this with

    'read()' is not understood on an open file. Writing is f.write(text), and reading
    is 'for line in f' - read(), readline(), readlines(), close() and flush() are not
    implemented yet

**Valid python, and mypy --strict and pylint are both content with it.** `f.read()`
hands back the whole file as one str, which is the natural form whenever a program
wants the text rather than the lines of it.

c++ can say the same thing. `std::ostringstream buffer; buffer << handle.rdbuf();`
leaves the whole file in one `std::string`, and a runtime header could offer it as a
single call the way `strip()` and `sorted()` are offered. Which of those two the
generated code should read as is the thing to settle first.

`readline()` and `readlines()` are the same question one step on. `close()` and
`flush()` are not: a `with` exists so that nothing has to call them, so refusing those
is a decision rather than a gap - and the one message covering all five says
"not implemented yet" about both kinds.

Walking the lines works and is tests/regression/files/with_open.py.
"""


def main() -> None:
    """Try to read a whole file at once"""
    with open('/etc/passwd', 'r', encoding='utf-8') as handle:
        print(handle.read())


if __name__ == '__main__':
    main()
