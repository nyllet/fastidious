"""Verify that the c++ keyword thread_local cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    thread_local = 1
    print(thread_local)

if __name__ == '__main__':
    main()
