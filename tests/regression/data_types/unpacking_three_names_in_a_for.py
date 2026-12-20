"""Three names unpacking a tuple of three each turn of a for loop

`for name, age, height in people():` becomes the structured binding two names do:

    for (const auto& [name, age, height] : people()) {

c++ binds as many names as the tuple's type says it has parts, so a tuple of three
takes three names, and any other number is refused in mypy's words. A name with a
leading underscore says that part is ignored, and a name only an assert reads is still
read where asserts are compiled.
"""


def people() -> list[tuple[str, int, float]]:
    """A name, an age and a height in metres, each"""
    return [("ada", 36, 1.65), ("bob", 41, 1.8)]


def main() -> None:
    """Walk the people three times"""
    for name, age, height in people():
        print(f"{name} is {age} and {height} m tall")
    for name, _, height in people():
        print(name, height)
    for name, age, height in people():
        assert age > 0 and height > 0
        print(name)


if __name__ == '__main__':
    main()
