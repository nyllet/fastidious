"""Verify that the c++ keyword co_await cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    co_await = 1
    print(co_await)

if __name__ == '__main__':
    main()
