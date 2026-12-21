"""Comprehensions and generator expressions with more than one if after a for

`if p if q` keeps what `if p and q` keeps, so the conditions are joined with `&&` in the
one filter's lambda. An `or` among them keeps its brackets there, since c++ binds `&&`
tighter than `||`. Each for keeps its own ifs, which a later for's names are not in the
scope of.
"""
import sys


def over_values(values: list[int]) -> None:
    """Filter a list with several ifs, counting, summing and building"""
    print([v for v in values if v % 2 == 0 if v > 4])
    print(sum(1 for v in values if v > 2 if v < 9))
    print(sum(v for v in values if v < 3 or v > 10 if v != 12))
    print(sorted({v % 5 for v in values if v > 3 if v < 11 if v != 7}))
    if any(v > 10 for v in values if v % 3 == 0 if v % 4 == 0):
        print("a multiple of twelve")


def over_rows(grid: list[list[int]], ages: dict[str, int]) -> None:
    """Several ifs after each of two fors, and after names unpacked from a dict"""
    print([cell for row in grid if len(row) > 1 if row[0] > 1
           for cell in row if cell % 2 == 1 if cell > 3])
    print({name: age for name, age in ages.items() if age > 18 if name != "cid"})


def main() -> None:
    """Filter with several ifs"""
    count = len(sys.argv)
    over_values([count, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12])
    over_rows([[count, 2, 3], [4, 5], [6, 7, 8, 9]], {"ann": 31, "bob": 17, "cid": 45})


if __name__ == '__main__':
    main()
