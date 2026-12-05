"""Verify that the c++ keyword constexpr cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    constexpr = 1
    print(constexpr)

if __name__ == '__main__':
    main()
