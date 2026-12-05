"""Verify that the break keyword is handled properly"""

def for_break() -> None:
    """Print numbers from 1 to 5, but stop if the number 3 is encountered"""
    for num in range(1, 6):
        if num == 3:
            print("Found 3! Breaking the loop.")
            break
        print(num)

def while_break() -> None:
    """Read words until the word 'quit' shows up
    """
    words = ["hello", "world", "quit", "unreachable"]
    index = 0
    while True:
        user_input = words[index]
        if user_input == "quit":
            print("Exiting the loop.")
            break
        print(f"You entered: {user_input}")
        index = index + 1


def main() -> None:
    """call relevant functions"""
    for_break()
    while_break()


if __name__ == '__main__':
    main()
