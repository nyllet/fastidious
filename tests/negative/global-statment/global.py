"""Global variable"""

COUNT = 0

def increment() -> None:
    """increment global variable"""
    global COUNT  # Declare 'COUNT' as global
    COUNT += 1    # Modify the global variable

if __name__ == '__main__':
    print("Before:", COUNT)  # Output: Before: 0
    increment()
    print("After:", COUNT)   # Output: After: 1
