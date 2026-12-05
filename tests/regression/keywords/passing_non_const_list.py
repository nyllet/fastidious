"""verify that containers are passed as non-const ref when modified in a function

python hands a function the caller's own list, so appending to it really does change
what the caller holds. A const reference cannot do that at all, and a copy would
compile and then quietly change nothing - so the second listing is the point: it is
the caller's list, with the element the helper added.

A function that only reads its list keeps the const reference, which says in the
signature that the caller's value comes back as it went in. Running the program cannot
tell a const reference from a plain one, which is what the generated c++ beside this
file is for.
"""


def print_int_list(lst: list[int]) -> None:
    """print a list of integers"""
    print("[")
    for i in lst:
        print(i)
    print("]")


def add_elem(myarg: list[int], myelem: int) -> None:
    """add one element to the incoming list"""
    myarg.append(myelem)


def main() -> None:
    """modify a list"""
    myints = [1, 2, 3]
    print_int_list(myints)
    add_elem(myints, 4)
    print_int_list(myints)

if __name__ == '__main__':
    main()
