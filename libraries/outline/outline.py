"""
Outline - BOB Standard Library
Version: 0.2.0
"""

VERSION = "0.2.0"

COLORS = {
    "red": "\033[31m",
    "green": "\033[32m",
    "yellow": "\033[33m",
    "blue": "\033[34m",
    "purple": "\033[35m",
    "cyan": "\033[36m",
    "white": "\033[37m",
    "reset": "\033[0m",
}


def outline(message=""):
    """Print a message."""
    print(message)


def version():
    """Return the library version."""
    return f"Outline {VERSION}"


def color(message, name="white"):
    """Print text using a terminal color."""
    code = COLORS.get(name.lower())

    if code is None:
        raise ValueError(f"Unknown color: {name}")

    print(f"{code}{message}{COLORS['reset']}")


def clear():
    """Clear the terminal screen."""
    print("\033[2J\033[H", end="", flush=True)
