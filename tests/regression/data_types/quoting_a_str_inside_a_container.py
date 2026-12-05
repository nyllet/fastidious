"""Which quote a str is shown in when it is inside a container

python prints a str on its own as the characters themselves and one **inside** a
container through `repr`, which puts quotes round it - and chooses between them so
that nothing has to be escaped. A single quote normally; a double one where the text
holds a single quote and no double; and where it holds both, a single one with the
singles escaped.

Writing one kind always puts an unescaped quote inside its own quotes, so `it's` shows
as `'it's'` - which is not what python prints and is not anything a reader can take
apart again.

**The container is the whole point**, as it is for a control character: printed on its
own the same str is written bare in both languages and the two agree whatever the rule
does, so the last line here would pass with no rule at all and the ones above it are
what fail.
"""


def main() -> None:
    """Print strings holding each arrangement of quotes"""
    plain: list[str] = ["plain"]
    single: list[str] = ["it's"]
    quoted: list[str] = ['he said "hi"']
    both: list[str] = ['both \' and "']
    bare: list[str] = ["'"]
    print(plain)
    print(single)
    print(quoted)
    print(both)
    print(bare)
    print("it's")


if __name__ == '__main__':
    main()
