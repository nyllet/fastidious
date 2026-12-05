"""Write a file and read it back

`open(name, 'w')` becomes a `std::ofstream` and `open(name, 'a')` adds
`std::ios::app`, so **the mode is part of the type**: `BuiltinType::File` remembers
which stream it is, and the two directions are kept apart. Reading a file opened for
writing, or writing to one opened for reading, is refused with a message of its own -
python raises `io.UnsupportedOperation` for both, just not until the line runs. See
tests/negative/keywords/.

**`f.write(text)` becomes `f << text`**, c++ writing to a stream with an operator where
python calls a method. Recognised during lowering, so codegen only ever prints the c++
shape. python's `write()` answers how many characters it wrote and `<<` answers the
stream; neither is worth pretending about, so the result answers nothing and using it
fails to compile rather than quietly meaning something else.

The path is a fixed one under /tmp so that python and the generated program write and
read the same file, and `os.remove` takes it away again at the end, so neither run
leaves anything behind. Each run writes before it reads in any case, so nothing from a
previous one can make the answer wrong.

`load()` strips the line it returns, and has to: python's `for line in f` keeps the
newline that ended the line and `std::getline` does not, so printing a raw line would
make this test differ from python for a reason that has nothing to do with writing -
see tests/extensions/file_lines_lose_the_newline.py.
"""

import os


def save(name: str, text: str) -> None:
    """Write one line to a file"""
    with open(name, 'w', encoding='utf-8') as handle:
        handle.write(text)


def load(name: str) -> str:
    """Read the first line of a file back, without its newline"""
    answer = ''
    with open(name, 'r', encoding='utf-8') as handle:
        for line in handle:
            answer = line.strip()
            break
    return answer


def add_to(name: str, text: str) -> None:
    """Add a line to a file without replacing what is there"""
    with open(name, 'a', encoding='utf-8') as handle:
        handle.write(text)


def line_count(name: str) -> int:
    """Count the lines of a file"""
    lines = 0
    with open(name, 'r', encoding='utf-8') as handle:
        for line in handle:
            if line:
                lines = lines + 1
    return lines


def main() -> None:
    """Write a file, add to it, and read it back"""
    where = '/tmp/fastidious_writing_to_a_file.txt'
    save(where, 'the text that was written\n')
    print(load(where))
    add_to(where, 'a second line\n')
    print(load(where))
    print(line_count(where))
    os.remove(where)


if __name__ == '__main__':
    main()
