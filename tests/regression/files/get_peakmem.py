"""Report whether this process has a peak memory size, without printing it

A whole program rather than one feature, and the only test asking for five of them at
once - each of which has a test of its own:

    with open(...) as file:
    for line in file:
    line.startswith('VmPeak:')
    line.strip()
    a function answering str | None

**The number is deliberately not printed.** VmPeak is the peak memory of whichever
process reads /proc/self/status, so python reports python's and the generated program
reports its own, and the two never agree. The suite compares the two outputs byte for
byte, so what is printed is whether the line was found at all, and the number is left
for a person to read rather than for a test to compare.

**The answer is an optional rather than an empty str**: there is no line to hand back
when none was found, and an empty str saying so would have to be told apart from a line
that is genuinely empty. `is None` is the whole question this program asks of it, so
nothing here ever unwraps it.
"""


def get_vmpeak() -> str | None:
    """Read VmPeak from /proc/self/status"""
    with open('/proc/self/status', 'r', encoding='utf-8') as file:
        for line in file:
            if line.startswith('VmPeak:'):
                return line.strip()
    return None


def main() -> None:
    """Say whether this process reports a peak memory size"""
    vm_peak_value = get_vmpeak()
    if vm_peak_value is None:
        print('VmPeak not found. This is probably not Linux then.')
    else:
        print('VmPeak found.')


if __name__ == '__main__':
    main()
