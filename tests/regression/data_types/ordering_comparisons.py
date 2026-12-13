"""Order numbers and strs with <, <=, > and >=

Two numbers compare as they do in python, an int and a float included. Two strs
compare character by character: a std::string compares its bytes as unsigned, which
puts utf-8 in the order python puts code points, so 'é' sorts after 'z' in both.

Two integers of different c++ types are compared with std::cmp_less and its
siblings, which compare the values. The built-in operator converts one side first,
which makes -2 larger than an unsigned 6, and an int compared with a literal past an
int is a question gcc answers while compiling and refuses. == and != go the same way.

The shape of the generated comparisons is the subject, so the c++ is pinned beside
this file.
"""
import sys


def described(answer: bool) -> str:
    """Spell an answer the way python prints it"""
    if answer:
        return "True"
    return "False"


def classify(value: int) -> str:
    """Say where a value lies"""
    if value < 0:
        return "negative"
    if value >= 10:
        return "large"
    if value <= 1:
        return "tiny"
    return "small"


def main() -> None:
    """Order a few things"""
    for value in [-5, 0, 3, 10]:
        print(classify(value))
    price = len(sys.argv) * 2.5
    print(described(price > 2))
    print(described(price <= 2.5))
    name = "ada"
    print(described(name < "bob"))
    accented = "é"
    print(described(accented > "z"))
    counted = len(sys.argv)
    print(described(counted < 1 + 1))
    print(described(counted < 5000000000))
    print(described(counted == 5000000000))
    widened = 5  # fastidious_type: unsigned int
    lowered = -1
    widened += 1
    lowered -= 1
    print(described(widened < lowered))
    print(described(widened > lowered))
    print(described(widened == lowered))
    steps = 0
    while steps < 3 and price > 1:
        steps += 1
    print(steps)


if __name__ == '__main__':
    main()
