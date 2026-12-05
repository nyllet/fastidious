"""A line read from a file keeps its newline in python and loses it here

python's `for line in f` hands over the line *and* the newline that ended it, so the
last character of `line` is `\n` for every line but possibly the last. c++ reads a file
with `std::getline`, which consumes the newline as the separator and does not put it in
the string.

fastidious follows `std::getline`. Writing the newline back on would mean generating
code no c++ programmer writes, and getting the last line of a file without a trailing
newline wrong; and the idiom this difference meets in practice - `line.strip()`,
`line.rstrip()` - removes the newline in both languages anyway, so most programs cannot
tell.

**`line.endswith(...)` is where it is plainly visible**: python asks the question of a
line that still ends in a newline, so `line.endswith('nologin')` is False there and
True here. `startswith` is untouched, the difference being at the other end.
tests/regression/data_types/string_prefixes.py therefore asks its questions of ordinary
strings rather than of lines read from a file.

**This is an extension rather than a deviation** because python prints something else,
not merely because it tokenizes differently: `python3 file_lines_lose_the_newline.py`
says the line kept its newline. The expected output is checked in.

**The file is one this test writes itself**, so the answer is the same on every machine
for a reason rather than by luck. Reading something the machine happens to provide asks
that the file exist, that it be readable, and that it decode as utf-8 - three questions
this test has no business asking, and the last one really does differ between the two
languages here. Only the first line is read, and nothing about its contents matters.
"""

import os


def write_sample(name: str) -> None:
    """Write the one line this test then reads back"""
    with open(name, 'w', encoding='utf-8') as handle:
        handle.write('a line that ends in a newline\n')


def first_line_report(name: str) -> str:
    """Say whether the first line of a file arrived with its newline"""
    answer = 'the file was empty'
    with open(name, 'r', encoding='utf-8') as handle:
        for line in handle:
            if '\n' in line:
                answer = 'the line kept its newline'
            else:
                answer = 'the line lost its newline'
            break
    return answer


def main() -> None:
    """Write a file with one line, and report on how that line came back"""
    where = '/tmp/fastidious_file_lines.txt'
    write_sample(where)
    print(first_line_report(where))
    os.remove(where)


if __name__ == '__main__':
    main()
