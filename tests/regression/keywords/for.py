"""Verify that for loops are handled properly"""

def looping_through_a_list() -> None:
    """iterate over a list"""
    fruits = ["apple", "banana", "cherry"]
    for fruit in fruits:
        print(fruit)

def looping_through_a_string() -> None:
    """iterate over a string"""
    for letter in "hello":  # 'char' would collide with a c++ keyword
        print(letter)

def looping_with_a_range() -> None:
    """iterate over a range"""
    for i in range(5):  # range(5) generates 0, 1, 2, 3, 4
        print(i)

def looping_with_a_custom_step_in_range() -> None:
    """iterate over a range with step 2"""
    for i in range(2, 10, 2):  # Start at 2, end before 10, step by 2
        print(i)

def looping_from_one_value_to_another() -> None:
    """iterate over a range with a start and a stop"""
    for i in range(3, 6):
        print(i)

def nested_loops() -> None:
    """nested for loops"""
    for i in range(3):
        for j in range(2):
            print(f"i={i}, j={j}")

def main() -> None:
    """call relevant functions"""
    looping_through_a_list()
    looping_through_a_string()
    looping_with_a_range()
    looping_with_a_custom_step_in_range()
    looping_from_one_value_to_another()
    nested_loops()

if __name__ == '__main__':
    main()
