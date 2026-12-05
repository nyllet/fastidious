"""The legendary hello world in elegant fastidous code"""

MESSAGE = "hello world!"
MESSAGE2 = "completed"

def printme(msg: str) -> None:
    """prints a message"""
    print(msg)

if __name__ == '__main__':
    printme(MESSAGE)
    printme(MESSAGE2)
