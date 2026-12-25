"""A file opened for writing and never named

Opening a file to write it empties it, which is sometimes all a program wants.
The stream is called file, the way a manager is called after its class.
"""
import os


def main() -> None:
    """Empty a file, and see that it is empty"""
    where = '/tmp/fastidious_open_without_as.txt'
    with open(where, 'w', encoding='utf-8') as handle:
        handle.write('something to lose\n')
    with open(where, 'w', encoding='utf-8'):
        print('emptied')
    lines = 0
    with open(where, encoding='utf-8') as handle:
        for _ in handle:
            lines += 1
    print(lines)
    os.remove(where)


if __name__ == '__main__':
    main()
