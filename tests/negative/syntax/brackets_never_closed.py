"""Verify that a bracket left open at the end of the file is reported, in python's words

Each kind left open is named, where the parser alone could only say the file ended
too early.

The expected diagnostic is checked in beside this file.
"""
LIMIT = ([{1
