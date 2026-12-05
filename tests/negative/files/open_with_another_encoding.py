"""open() given an encoding that is not utf-8

**python accepts this** and reads the file as latin-1, which for a file that really is
latin-1 is the right answer.

fastidious refuses it. A `std::ifstream` reads bytes and has nowhere to be told
anything else, so the encoding would be accepted here and then quietly ignored while
the file was read - a silent wrong answer, which is the failure this project works
hardest to avoid. utf-8 is the one spelling whose *bytes* survive a byte stream
unchanged, which is what makes it the one worth accepting:

    the encoding has to be the literal "utf-8". A c++ stream reads bytes and has
    nowhere to be told anything else, so any other encoding would be accepted here and
    then quietly ignored while the file was read

**What utf-8 buys is the bytes, not the checking.** python decodes what it reads and
raises on a byte that is not valid utf-8; the generated stream hands the bytes over and
says nothing, so even the accepted spelling is honoured only as far as the content is
already well formed. Measured over a file holding one `0xe9` at offset 40010, on line
2001 of 4001:

    python       1638 lines, then UnicodeDecodeError, exit 1
    fastidious   4001 lines, exit 0

**Note where python stopped**: not at the line holding the byte and not at the start, but
at a read buffer boundary, a TextIOWrapper decoding a whole buffer at a time. So the two
do not merely disagree about the bad line - they disagree from an unpredictable point
onwards, and how much correct output comes first depends on the buffer size rather than
on anything in the program.

`isWellFormedUtf8` already exists in src/source_check.cpp, where it refuses a source file
python itself would not read. What is missing is the same question asked of a line that
was *read*, which means a runtime header called from the generated loop, at a cost on
every line of every file any generated program ever reads. **That cost is the decision,
not the code**, and doing nothing is defensible - in which case this file and
open_without_encoding.py should say that the encoding is required, matching python's
spelling, and ignored. None of it weakens the rule here, which is about an encoding that
would change every byte rather than only the bad ones.

The failing program cannot be written at all, which is why that gap has no test of its
own: fastidious has no way to create a file with an invalid byte in it - binary mode is
refused, and a str written through `encoding='utf-8'` is valid utf-8 by construction - so
it would need a data file of deliberate bad bytes checked in beside it, marked `-text`
the way tests/negative/syntax/windows_line_endings.py is, and the harness has no concept
of a test that owns one.

`utf8` is accepted too, python treating the two spellings as one. Leaving the encoding
out altogether is refused separately - see open_without_encoding.py.
"""


def main() -> None:
    """Read a file as latin-1"""
    with open('/etc/passwd', 'r', encoding='latin-1') as handle:
        for line in handle:
            print(line)


if __name__ == '__main__':
    main()
