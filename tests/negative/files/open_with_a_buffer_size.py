"""open() given more than a name and a mode

**python accepts this**: the third positional argument of `open()` is the buffer size,
and `errors`, `newline`, `closefd` and `opener` follow it.

fastidious refuses everything after the mode. A `std::ifstream` is constructed from a
name and an open mode and nothing else - buffering is `pubsetbuf` on the stream's own
buffer, and the error and newline policies have no equivalent at all - so passing one
on would mean silently dropping it, which is worse than saying so:

    open() takes a name and a mode here, and nothing else positionally. Buffering and
    the error policy have no equivalent to pass on to a c++ stream

`encoding=` is the one keyword argument that is not only accepted but required - see
open_without_encoding.py.
"""


def main() -> None:
    """Ask for an unbuffered read"""
    with open('/etc/passwd', 'r', 1, encoding='utf-8') as handle:
        for line in handle:
            print(line)


if __name__ == '__main__':
    main()
