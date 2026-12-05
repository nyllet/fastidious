"""Misusing old style type hints"""

def main() -> None:
    """Give a misleading type hint"""
    x: str = 0
    print(x)

if __name__ == '__main__':
    main()
