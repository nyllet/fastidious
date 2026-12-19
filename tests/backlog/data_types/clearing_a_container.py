"""Emptying a list, a set and a dict with clear()

NOT SUPPORTED YET. fastidious rejects this with

    fastidious has no c++ meaning for 'list.clear()' yet

and the same for a set and a dict. Each one is a member of the same name in c++ - a
std::vector, a std::set and the Boost.MultiIndex container behind fastidious::dict all
have `clear()` - so nothing has to be decided, only recognised: the member answers
nothing, as python's answers None, and it can stand anywhere a method that changes the
container can.

A container emptied and filled again is here too, so that clearing is seen to leave
something usable behind rather than only something that prints as empty.
"""


def main() -> None:
    """Empty three containers, and fill one again"""
    numbers = [1, 2, 3]
    seen = {'a', 'b'}
    ages = {'ann': 31, 'bob': 42}
    numbers.clear()
    seen.clear()
    ages.clear()
    print(numbers, len(seen), len(ages))
    numbers.append(4)
    print(numbers)


if __name__ == '__main__':
    main()
