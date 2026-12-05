"""Tuples are immutable, ordered collections, often used to store related data."""

def creating_a_tuple() -> None:
    """Tuples are defined using parentheses () or simply by separating values with commas"""

    empty_tuple = ()  # Empty tuple
    if empty_tuple:
        print(empty_tuple)

    single_element_tuple = (42,)  # Tuple with one element (note the trailing comma)
    print(single_element_tuple)

    my_tuple = (1, 2, 3, "hello", 4.5)  # Tuple with multiple elements

    another_tuple = 1, 2, 3, "world"  # Without parentheses (tuple packing)

    print(my_tuple)        # Output: (1, 2, 3, 'hello', 4.5)
    print(another_tuple)   # Output: (1, 2, 3, 'world')


def accessing_tuple_elements() -> None:
    """Tuples are indexed, starting from 0"""

    my_tuple = (10, 20, 30, 40, 50)

    print(my_tuple)  # Output: 10

    print(my_tuple[-1])  # Output: 50

    print(my_tuple[1:3])  # Output: (20, 30)

def unpacking_a_tuple() -> None:
    """You can unpack a tuple into individual variables"""

    my_tuple = (1, 2, 3)
    a, b, c = my_tuple

    print(a)  # Output: 1
    print(b)  # Output: 2
    print(c)  # Output: 3

def tuple_methods() -> None:
    """
    Tuples have two built-in methods

    count(x): Returns the number of times x appears in the tuple.
    index(x): Returns the index of the first occurrence of x.
    """
    my_tuple = (1, 2, 2, 3, 4, 2)

    print(my_tuple.count(2))  # Output: 3

    print(my_tuple.index(3))  # Output: 3

def concatenating_tuples() -> None:
    """You can combine tuples using the + operator"""

    tuple1 = (1, 2, 3)
    tuple2 = (4, 5, 6)

    combined_tuple = tuple1 + tuple2
    print(combined_tuple)  # Output: (1, 2, 3, 4, 5, 6)

def checking_if_an_element_exists() -> None:
    """You can use the in keyword to check if an element exists in a tuple"""

    my_tuple = (1, 2, 3, "hello")

    print(2 in my_tuple)      # Output: True
    print("world" in my_tuple) # Output: False

def iterating_over_a_tuple() -> None:
    """You can loop through a tuple using a for loop"""

    my_tuple = ("apple", "banana", "cherry")

    for item in my_tuple:
        print(item)

def nested_tuples() -> None:
    """Tuples can contain other tuples"""

    nested_tuple = (1, 2, (3, 4), 5)

    print(nested_tuple)  # Output: (3, 4)
    print(nested_tuple)  # Output: 3

def tuples_vs_lists() -> None:
    """
    Tuples are immutable (cannot be modified after creation).
    Lists are mutable (can be modified after creation).
    """

    my_list = [1, 2, 3]
    print(my_list)
    my_list = [4]  # This is allowed
    print(my_list)  # Output: [4]

    my_tuple = (1, 2, 3)
    print(my_tuple)

def main() -> None:
    creating_a_tuple()
    accessing_tuple_elements()
    unpacking_a_tuple()
    tuple_methods()
    concatenating_tuples()
    checking_if_an_element_exists()
    iterating_over_a_tuple()
    nested_tuples()
    tuples_vs_lists()

if __name__ == '__main__':
    main()
