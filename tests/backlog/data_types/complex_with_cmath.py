"""Verify some complex number calculations using cmath"""

import cmath

def calculate() -> None:
    """Perform the calculations"""
    z = 1 + 1j

    phase = cmath.phase(z)  # Calculate the phase (angle) of the complex number
    print("Phase of z:", phase)

    polar = cmath.polar(z)  # Calculate the polar form
    print("Polar form of z:", polar)

    r, phi = polar  # Unpack the tuple into r and phi
    rectangular = cmath.rect(r, phi)  # Convert back to rectangular form
    print("Rectangular form of z:", rectangular)

def main() -> None:
    """The main function"""
    calculate()


if __name__ == '__main__':
    main()
