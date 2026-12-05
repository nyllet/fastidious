"""Verify that the c++ keyword const cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    const = 1
    print(const)

if __name__ == '__main__':
    main()
