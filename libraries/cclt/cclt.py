"""
CCLT - BOB Math Library
Version: 0.1.0
"""

VERSION = "0.1.0"


def add(a, b):
    return a + b


def sub(a, b):
    return a - b


def mul(a, b):
    return a * b


def div(a, b):
    if b == 0:
        raise ZeroDivisionError("Cannot divide by zero")
    return a / b
