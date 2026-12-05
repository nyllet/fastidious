"""Verify basic handling of complex numbers"""

def create_and_print() -> None:
    """Create two complex numbers and print them"""
    z1 = 3 + 4j
    z2 = 5 - 2j

    print("z1:", z1)
    print("z2:", z2)

    print("Real part of z1:", z1.real)  # Access real and imaginary parts
    print("Imaginary part of z1:", z1.imag)

def arithmetic_operations() -> None:
    """Let's see if things add up"""
    z1 = 3 + 4j
    z2 = 5 - 2j

    addition = z1 + z2  # Addition
    print("Addition:", addition)

    subtraction = z1 - z2  # Subtraction
    print("Subtraction:", subtraction)

    multiplication = z1 * z2  # Multiplication
    print("Multiplication:", multiplication)

    division = z1 / z2  # Division
    print("Division:", division)


def use_built_in_functions() -> None:
    """Check abs and conjugate"""
    z = 3 + 4j

    abs_z = abs(z)  # Absolute value (magnitude)
    print("Absolute value of z:", abs_z)

    conjugate_z = z.conjugate()  # Complex conjugate
    print("Conjugate of z:", conjugate_z)


def main() -> None:
    """Putting it all together"""
    create_and_print()
    arithmetic_operations()
    use_built_in_functions()

if __name__ == '__main__':
    main()
