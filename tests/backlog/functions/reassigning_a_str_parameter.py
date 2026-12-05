"""Giving a str parameter a new value

python rebinds the local name and leaves the caller's own value alone. fastidious
refuses it, and what decides the refusal is the parameter's **type**: a scalar is passed
by value and may be given a new one, where a str, a container or a class instance is
passed by reference and may not.

**Reference rather than const reference is the thing to say**, and it is what makes this
worth refusing rather than leaving to the c++ compiler. A container the body changes in
place is passed by a plain reference, so rebinding one would compile perfectly well and
assign *through* that reference, changing the caller's value - where python changes
nothing the caller can see. Failing to compile is only how the read-only half would go
wrong.

What it waits for is the shape a c++ author writes for a parameter the body rebinds:
take it **by value**. python's semantics are then exact, a copy being what the caller is
left with either way.

**python runs this, and mypy and pylint are content with it**, so the refusal is
fastidious's own.

`tests/regression/keywords/reassigning_a_parameter.py` is the accepting side, where the
parameter is a scalar and the rebinding is ordinary c++.
"""


def shout(text: str) -> None:
    """Add a mark and print it"""
    text = text + "!"
    print(text)


if __name__ == '__main__':
    shout("hello")
