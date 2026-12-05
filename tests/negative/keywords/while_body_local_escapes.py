"""Rejected: a name declared inside a while body, used after the loop

**python accepts this**; fastidious has block scope, so the name dies with the body:

    'inside' has not been declared

The same rule as for_body_local_escapes.py: a while body is a scope of its own, and
both walking passes have to put the enclosing one back when they leave it.
"""


def main() -> None:
    """Loop once, then look at what the body declared"""
    countdown = 1
    while countdown == 1:
        inside = countdown
        countdown = 0
    print(inside)


if __name__ == '__main__':
    main()
