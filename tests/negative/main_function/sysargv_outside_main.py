"""Verify that sys.argv is only accessible from the main function"""

import sys

def validate_input(input_str: str) -> bool:
    """Verify that sys.argv is not permitted here"""
    if len(sys.argv) != 2:
        return False
    return input_str is not None

if __name__ == "__main__":
    user_input = sys.argv[1]
    if not validate_input(user_input):
        sys.exit(2)  # Custom return code for invalid input
    sys.exit(0)  # Success
