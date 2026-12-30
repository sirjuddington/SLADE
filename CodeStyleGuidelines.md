# SLADE Code Style Guidelines

When submitting code contributions to SLADE, please follow the guidelines in this file.

This is currently a WIP and will be added to over time.

## General

### Clang-Format

A `.clang-format` file is provided in the `src/` directory to keep the general code style (whitespace, bracers, etc.) consistent between source files. Please run clang-format on any modified or added code. Most IDEs should have some way of running this either built-in or via plugin, or you can run it manually.

## Naming

- Variables in `snake_case`
  - Private member variables use an underscore postfix, eg. `member_variable_`
- Functions in `camelCase`
- Types (classes, structs etc.) in `UpperCamelCase`

## Classes & Structs

- Classes should not have public member variables. Use getter and setter functions instead where required
  - Getters should be named after the variable they return, eg. `memberVariable()` (no `get` prefix)
- Use `struct`s for simple data containers with public member variables, where encapsulation is not necessary
  - If any private members are required it should be a `class` instead

## C++ Features

- Prefer using `auto` for variable assignment, eg. `auto foo = bar();` instead of `SomeLongClassName foo = bar();`
  - Be careful to use `auto&` where a function returns a reference to avoid unintended copying
- Use `nullptr` to represent null pointers, not `NULL` or `0`
- When passing large objects to functions that should not be copied, prefer passing by reference rather than pointer, unless the parameter is expected to sometimes be `nullptr` (and is checked by the function)

## Other

- The main header file has `using`s for a bunch of basic standard library types, such as `std::string` and `std::vector`. This allows you to use these types without the `std::` prefix throughout the code (and is preferred this way as these types are used a lot)
