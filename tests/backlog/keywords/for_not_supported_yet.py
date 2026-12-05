"""For loops over things fastidious cannot walk yet

Everything here is meant to work eventually, so it is a positive test that fails
for now rather than a negative one. What each function is waiting for:

  looping_through_dictionary_items  dicts, and unpacking two names at once
  looping_through_a_list_with_index_and_value  enumerate()
  looping_through_multiple_lists_with_zip      zip()
  looping_with_a_condition                     the % operator
  looping_with_a_custom_iterable               generators, ie yield

A for loop over a list, a string or a range works, and lives in for.py; `break` and
`continue` work too, in break.py and continue.py. What is left below is what does
not.
"""

from typing import Generator

def looping_through_dictionary_items() -> None:
    """iterate over a dictionary"""
    person = {"name": "Alice", "age": 25, "city": "Gothenburg"}
    for key, value in person.items():
        print(key, ":", value)

def looping_through_a_list_with_index_and_value() -> None:
    """iterate over an enumeration"""
    fruits = ["apple", "banana", "cherry"]
    for index, fruit in enumerate(fruits):
        print(index, fruit)

def looping_through_multiple_lists_with_zip() -> None:
    """iterate over two zipped lists"""
    fruits = ["apple", "banana", "cherry"]
    quantities = [5, 3, 2]
    for fruit, quantity in zip(fruits, quantities):
        print(f"{fruit}: {quantity}")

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
    looping_through_a_list_with_index_and_value()
    looping_through_multiple_lists_with_zip()
    looping_with_a_condition()
    looping_with_a_custom_iterable()

if __name__ == '__main__':
    main()
