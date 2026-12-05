"""Verify that the c++ keyword noexcept cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    noexcept = 1
    print(noexcept)

if __name__ == '__main__':
    main()
