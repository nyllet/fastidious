"""Verify that the c++ keyword static_assert cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    static_assert = 1
    print(static_assert)

if __name__ == '__main__':
    main()
