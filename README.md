BOB

BOB is a lightweight experimental programming language built with C++.

It features a custom lexer, a simple interpreter, and extensible libraries for output and mathematical operations.

Features

- Custom C++ lexer
- Token-based interpreter
- String, integer, and decimal variables
- Python library integration
- Outline standard library
- CCLT mathematics library
- Syntax highlighting in the terminal

Installation

Clone the repository:

git clone https://github.com/cathub404-dev/BOB.git
cd BOB

Build

Requirements:

- C++17 compiler
- Python 3

Compile:

clang++ -std=c++17 -O2 src/lexer.cpp src/highlighter.cpp -o bob

Hello World

show *outline*

outline("Hello from BOB!")

Run:

./bob examples/hello.bob

Variables

show *outline*

box name = "BOB"
wave gravity = 9.81
cake age = 15

outline(name)
outline(gravity)
outline(age)

- "box": string
- "wave": decimal
- "cake": integer

Mathematics

show *outline*
show *cclt*

cake a = 10
cake b = 5

outline(cclt.add(a, b))
outline(cclt.sub(a, b))
outline(cclt.mul(a, b))
outline(cclt.div(a, b))

Libraries

Library| Description| Version
Outline| Output and terminal utilities| 0.2.0
CCLT| Mathematical operations| 0.1.0

Project Status

BOB is an experimental programming language.

Current development version: 0.1.0

License

MIT License.