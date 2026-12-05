"""verify that reassigning a variable works as expected

A scalar parameter is passed by value, so the name may be given a new one and the
caller's own value is untouched - which is what python does for an int as well. The
third line printed is what says so: it is the caller's 0, not the 1 the function made.

A str, a container or a class instance is passed by const reference instead and is
refused, there being no copy to give a new value to.
"""


def increase_param(b: int) -> None:
    """increase the parameter by one"""
    b = b + 1
    print(b)


if __name__ == '__main__':
    a = 0
    print(a)
    increase_param(a)
    print(a)
