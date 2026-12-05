"""Verify that eval is rejected"""

def main() -> None:
    """Use eval"""
    x = 42
    exec("x = 100")
    print(x)

if __name__ == '__main__':
    main()
