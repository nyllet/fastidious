"""None cannot be assigned to a variable

c++ has no value meaning "nothing" that a plain variable can hold, and fastidious does
not use pointers, so there is nothing to generate for `a = None`. Refusing it by name
is better than letting it reach a pass that has no answer and throws.

**python accepts this**, and so do mypy and pylint - `a` is simply of type None. This is
therefore one of the places fastidious is deliberately stricter, like `pass` placement
and `# type:` comments.

**The annotated form is how to say it**: `a: int | None = None` is accepted and
becomes `std::optional<int> a = std::nullopt;`. This file is about the bare `a = None`,
where there is no declared type for the optional to hold.
"""


def main() -> None:
    """Try to give a variable the value None"""
    a = None
    print(a)


if __name__ == '__main__':
    main()
