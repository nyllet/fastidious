"""print() given keyword arguments it does not take, or cannot take yet

end and sep are understood. file and flush are python's too, and have no translation
yet; anything else is python's TypeError:

    print() got an unexpected keyword argument 'colour'

A print() of nothing that ends with nothing writes nothing at all, and is refused as
code that can go.
"""


def main() -> None:
    """Print with what print() does not take"""
    print("flushed", flush=True)
    print("coloured", colour="red")
    print(end="")


if __name__ == '__main__':
    main()
