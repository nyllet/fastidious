"""The format spec asked of a str, in each shape the two languages share.

python's '0' in front of the width fills with zeros and keeps whatever
alignment applies; c++ has that flag for numbers alone and will not compile
with it. Written as the fill character it already means, the two print the
same text, which is what every line here checks.

A precision truncates a str in both languages - 'hello' to '.2' is 'he' -
and an explicit fill is the author's, so a '0' behind one asks for nothing.
"""


def main() -> None:
    """Pad and truncate a str every way the spec can ask for."""
    word = "hi"
    print(f"[{word:05}]")
    print(f"[{word:>05}]")
    print(f"[{word:^05}]")
    print(f"[{word:*>05}]")
    print(f"[{word:>0}]")
    print(f"[{word:>5}]")
    longer = "hello"
    print(f"[{longer:.2}]")
    print(f"[{longer:.2s}]")
    print(f"[{longer:0>8.3}]")


if __name__ == "__main__":
    main()
