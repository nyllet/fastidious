"""Binary mode asked for together with an encoding

**python refuses this itself** - `ValueError: binary mode doesn't take an encoding
argument` - so it is refused here however much of the mode string fastidious comes to
understand. Binary mode hands back bytes, which have not been decoded and so have no
encoding to be read with; asking for both is asking for a file to be left alone and
decoded at the same time.

That is what separates this from
tests/backlog/files/open_with_a_mode_that_is_not_implemented.py, which is the same
mode letter and a different question. `'b'` on its own is valid python waiting for a
`bytes` type over here. `'b'` with an encoding is valid in neither language and never
will be, which is why one is a backlog entry and this is a negative test.

fastidious requires an encoding on every open(), which
tests/negative/files/open_without_encoding.py covers, so an author reaching for
binary mode writes exactly this pair. That is why the two refusals carry different
sentences: the one beside this asks the author to wait, and waiting is no help to a
combination python will not accept either.

**mypy and pylint are both content with it** (pylint scores it 10.00/10), neither
checking a mode string against its keyword arguments.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Read a file in binary mode, and ask for it to be decoded as well"""
    with open('/etc/hostname', 'rb', encoding='utf-8') as handle:
        for line in handle:
            print(line)


if __name__ == '__main__':
    main()
