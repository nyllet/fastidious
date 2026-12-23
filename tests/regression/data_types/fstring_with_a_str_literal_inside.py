"""An f-string placeholder holding a str literal

python 3.12 lets a placeholder hold a string literal, and two shapes reach for it all
the time: joining a list for printing, and choosing between two words.

A str literal is a char array in c++, which cannot be added to another, so a literal
standing alone in a placeholder becomes part of the text around it, and a choice
between literals is made a std::string before anything is added to it. A doubled
brace splits the text in two the same way, and is joined back up.
"""
import sys


def summary(words: list[str], done: bool) -> str:
    """The words joined, and whether the work is done"""
    return f"{', '.join(words)}: {'done' if done else 'pending'}"


def main() -> None:
    """Summarise twice, then build text from literals alone"""
    print(summary(["alpha", "beta"], True))
    print(summary(["gamma"], False))
    finished = len(sys.argv) > 0
    joined = f"{'a'}{'b'}"
    chosen = f"<{'yes' if finished else 'no'}>"
    braced = f"{{{'c'}}}"
    print(joined + chosen + braced)
    print(f"[{'yes' if finished else 'no'}]")


if __name__ == '__main__':
    main()
