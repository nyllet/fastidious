"""Basic example of lists"""

def main() -> None:
    """Perform some simple list operations"""
    my_list = [1, 2, 3]
    my_list.append(4)       # [1, 2, 3, 4]
    my_list.pop()           # Returns 4, list becomes [1, 2, 3]
    print(my_list)          # [1, 2, 3]

if __name__ == '__main__':
    main()
