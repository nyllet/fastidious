"""For loops over things fastidious cannot walk yet

Everything here is meant to work eventually, so it is a positive test that fails
for now rather than a negative one. It is waiting for the annotation of
count_up_to: `Generator[int, None, None]` from typing, where fastidious reads a
generator's type as `Iterator[int]` from collections.abc so far.
"""

from typing import Generator

def looping_through_dictionary_items() -> None:
    """iterate over a dictionary"""
    person = {"name": "Alice", "age": "25", "city": "Gothenburg"}
    for key, value in person.items():
        print(key, ":", value)

def looping_with_a_condition() -> None:
    """if statement within for"""
    numbers = [1, 2, 3, 4, 5]
    for num in numbers:
        if num % 2 == 0:
            print(f"{num} is even")
        else:
            print(f"{num} is odd")

def count_up_to(n: int) -> Generator[int, None, None]:
    """int generator"""
    i = 1
    while i <= n:
        yield i
        i += 1

def looping_with_a_custom_iterable() -> None:
    """loop over generator function"""
    for num in count_up_to(5):
        print(num)

def main() -> None:
    """call relevant functions"""
    looping_through_dictionary_items()
    looping_with_a_condition()
    looping_with_a_custom_iterable()

if __name__ == '__main__':
    main()
