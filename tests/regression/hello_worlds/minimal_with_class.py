"""The legendary hello world in elegant fastidous code"""

class HelloWorld:
    """Store a greeting and prints it on demand"""

    def __init__(self, greet: str):
        self.greeting = greet

    def printme(self) -> None:
        """print the greeting"""
        print(self.greeting)

def main() -> None:
    """create an object and call a method"""
    hw = HelloWorld("hello world!")
    hw.printme()

if __name__ == '__main__':
    main()
