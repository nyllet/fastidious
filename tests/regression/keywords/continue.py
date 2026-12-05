"""Verify that the continue keyword is handled properly"""

def for_continue() -> None:
    """Print the numbers from 0 to 4, but skip the number 2"""
    for num in range(5):
        if num == 2:
            print("Skipping 2.")
            continue
        print(num)

def while_continue() -> None:
    """Read words until 'stop', passing over the ones that say 'skip'

    The index moves on before the continue, or the loop would never end.
    """
    words = ["hello", "skip", "world", "stop"]
    index = 0
    while True:
        user_input = words[index]
        index = index + 1
        if user_input == "skip":
            continue
        if user_input == "stop":
            print("Exiting the loop.")
            break
        print(f"You entered: {user_input}")


def main() -> None:
    """call relevant functions"""
    for_continue()
    while_continue()


if __name__ == '__main__':
    main()
