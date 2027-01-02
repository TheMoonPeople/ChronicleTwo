# Port
Rules for the port, in addition to the root `AGENTS.md`.

# Structure
- `src` and `include` contain the port's source code.
- Never edit `ps2` files for port changes. PS2 builds must remain byte-identical.

# Code Style
- Use modern C++ 26.
- Functions, constants and globals specific to one cpp file are placed in an anonymous namespace.
- Never use `goto`.
- Use enum classes in place of hardcoded integers.
- Use `nullptr` rather than `0`/`NULL`, and C++ casts rather than C-style or functional casts (enforced by `.clang-tidy`).
- Where relevant, use `std::unique_ptr` or `std::shared_ptr` instead of fixed buffers.

# Port Documentation
- Utilise Doxygen comment formatting, without `@mangled` `@address` `@size` etc. as required for PS2 code
- All structs, classes, struct fields, functions and globals have a brief one-sentence comment specifying their purpose.
- Structs, classes and functions use multi-line comments in the style `/** */`. Comments are at least three lines with the brief vertically centred (not horizontally). Do not use `@brief`.
- Struct fields use comments of the style `/**< */` on one line.
- Keep header documentation consistent with nearby documented headers.
- Code documentation and comments state only the purpose of code, not how information was attained.
