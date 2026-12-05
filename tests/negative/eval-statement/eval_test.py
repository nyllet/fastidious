"""Verify that eval is rejected"""

def main() -> None:
    """Use eval"""
    x = 10
    user_input = "x + 5"
    result = eval(user_input)  # result will be 15
    print(result)

if __name__ == '__main__':
    main()
