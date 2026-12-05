"""Verify class without methods"""

class Point:
    """The minimal class"""

if __name__ == '__main__':
    p = Point()
    q = Point()
    if p is q:
        print("p and q are the same object")
    else:
        print("p and q are different objects")
