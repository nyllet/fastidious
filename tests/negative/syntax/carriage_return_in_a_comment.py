"""A carriage return in the middle of a comment

python ends a line at a lone carriage return, so what follows it is a line of its
own - and here that is another comment, which is why python reads this file quite
happily and runs it. The c++ preprocessor ends the line there too, and what follows
a `#` is a directive to it rather than more prose, so the comment fastidious carries
over arrives as `invalid preprocessing directive`.

Three readers, three meanings: one comment to fastidious, two to python, and a
directive to the compiler fastidious feeds. Refusing it is the only answer that does
not pick one of them silently - and it is the floor rather than a stricter call of
fastidious's own: pylint reports `E2511 invalid-character-carriage-return` and scores
the file 0.00/10.

**The bytes are the test**, so this file is marked `-text` in `.gitattributes`: a
checkout that normalised it would make it pass for the wrong reason. Most carriage
returns are the windows line ending, which has its own message and its own test.
"""

# a comment that is cut in half by a carriage return# and this is what follows it


def main() -> None:
    """Say something"""
    print("hello")


if __name__ == "__main__":
    main()
