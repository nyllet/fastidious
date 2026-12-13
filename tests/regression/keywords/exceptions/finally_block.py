"""Run a finally block however the try statement is left

c++ has no finally. Its idiom is an object whose destructor does the work, which
runs however the scope it was declared in is left: fastidious::finally, the C++ Core
Guidelines' final_action. The guard is declared in a scope of its own before the
try, so its action runs after a handler, as python's finally block does, and while
an exception nothing here catches is on its way out.
"""


class ParseError(Exception):
    """Raised for text that is not a number"""


def cleanup(step: str) -> None:
    """Say which step has been cleaned up after"""
    print(f"cleaned up after {step}")


def parse(text: str) -> int:
    """Raise ParseError for anything but the two numbers it knows"""
    if text == "one":
        return 1
    if text == "two":
        return 2
    raise ParseError(f"not a number: {text}")


def caught(text: str) -> None:
    """Catch the exception, and clean up after the handler"""
    try:
        print(parse(text))
    except ParseError as e:
        print(f"caught: {e}")
    finally:
        cleanup(text)


def passed_on(text: str) -> int:
    """Clean up on the way out, the exception still going"""
    try:
        return parse(text)
    finally:
        cleanup(text)


def first_known(words: list[str]) -> str:
    """Leave the loop with break and continue, cleaning up after each turn"""
    found = "nothing"
    for word in words:
        try:
            if word == "skip":
                continue
            if word == "one":
                found = word
                break
            print(f"looked at {word}")
        finally:
            cleanup(word)
    return found


def nested() -> None:
    """Run the inner finally block before the outer one"""
    attempts = 0
    try:
        try:
            attempts = attempts + 1
            print(passed_on("three"))
        finally:
            print("inner")
            attempts = attempts + 1
    except ParseError as e:
        print(f"outer caught: {e}")
    finally:
        print(f"outer after {attempts} attempts")


def main() -> None:
    """Leave a try statement every way there is"""
    caught("one")
    caught("ten")
    print(passed_on("two"))
    print(first_known(["two", "skip", "one", "four"]))
    nested()


if __name__ == '__main__':
    main()
