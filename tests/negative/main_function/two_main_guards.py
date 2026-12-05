"""Two main guards in one module.

python runs every guard it is given, so this prints the first block and then whatever
the second one does.

mypy is clean and pylint scores this 10.00/10, neither having a reason to object: it is
ordinary python that happens to have no single entry point to translate into. The
refusal is fastidious's own, on the shape of the c++ it would otherwise have to write.

The second guard is the one reported, the first being the one to keep.
"""


def helper() -> None:
    """Print something."""
    print("helper")


if __name__ == "__main__":
    print("the first guard")

if __name__ == "__main__":
    helper()
