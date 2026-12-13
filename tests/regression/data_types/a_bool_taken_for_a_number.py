"""A bool where python takes it for the number it is, and a tuple's width

python formats a bool given a format spec as the int it is, so f"{flag:>3}" is '  1'
where std::format would write 'true'; it is cast to an int first. True ** 2 is the
int 1, which fastidious::power answers for a bool base rather than multiplying bools.

len() of a tuple is its width, which is part of its type in both languages, so it is
written as the number.
"""
import sys


def main() -> None:
    """Use a bool as a number, and count a tuple"""
    flag = len(sys.argv) == 1
    print(f"[{flag:>3}]")
    print(flag ** 2)
    pair = (len(sys.argv), "x")
    print(len(pair))


if __name__ == '__main__':
    main()
