"""Assignments to what cannot be assigned to

Each is refused while parsing. python refuses all but the last two with a
SyntaxError, and fastidious says it in python's words. The last two are valid
python, unpacking into a bracketed tuple and a list; fastidious unpacks only into
names written without brackets, and says so.
"""


def ready() -> bool:
    """Whether it is"""
    return True


def main() -> None:
    """Assign to each in turn"""
    first = 1
    second = 2
    ready() = first
    (1) = first
    ('text') = first
    (None) = first
    (True) = first
    (first if ready() else second) = 3
    (f'{first}') = second
    (first + second) = 3
    (first, second) = (3, 4)
    [first, second] = [3, 4]
    print(first, second)


if __name__ == '__main__':
    main()
