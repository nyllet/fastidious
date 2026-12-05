"""sorted() over a dict, which answers its keys in order.

python walks a dict by key, so sorted(d) and sorted(d.keys()) are the same
list. Both are written here because they take different roads: one walks the
dict itself, the other sorts the list keys() hands back.
"""


def main() -> None:
    """Sort a dict both ways, and read a value back through a sorted key."""
    scores = {"beta": 2, "alpha": 1, "gamma": 3}
    print(sorted(scores))
    print(sorted(scores.keys()))
    for key in sorted(scores):
        print(key, scores[key])


if __name__ == "__main__":
    main()
