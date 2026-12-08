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
- Types (classes, structs etc.) in `PascalCase`

## C++ Features

- Prefer using `auto` for variable assignment, eg. `auto foo = bar();` instead of `SomeLongClassName foo = bar();`
  - Be careful to use `auto&` where a function returns a reference to avoid unintended copying
- Use `nullptr` to represent null pointers, not `NULL` or `0`
