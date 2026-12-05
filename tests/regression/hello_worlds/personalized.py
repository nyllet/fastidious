"""The legendary hello world with a personalized message"""

from os import getenv

USER = getenv("USER", "stranger")  # Get the USER environment variable

if __name__ == '__main__':
    print(f"hello {USER}!")  # Print the value
