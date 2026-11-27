# Contributing

Thank you for contributing in this project! You may help by doing the following:

- Reporting bugs
- Suggesting enhancements
- Creating pull requests and branches for new features, while respecting the project's [coding guidelines](#coding-guidelines) above.

## Coding guidelines

### AI-Generated content

Usage of generative artificial intelligence is strictly prohibited within the project. The goal of this OS is to learn computer fundamentals, and AI hinders this objective.

### Text case & Prefixes

Here are the different writing conventions used throughout the project (heavily inspired by GNU C):

```
Macros:                     SCREAMING_SNAKE_CASE
Functions:                  snake_case
Structs & Typedefs:         snake_case
Enums:                      snake_case

Globals:                    g_*     (e.g: g_lim_hhdm_offset)
File operations:            f*      (e.g: fprintf, fread)
Kernel-specific operations: k*      (e.g: kalloc, kmain)
Structs & Typedefs:         *_t     (e.g: framebuffer_t)
```

### Naming

Here are some guidelines for naming symbols troughout the project.

- Keep function names short and concise.
- Function names should be 16 characters or less
- Functions should start with the namespace, then the action (e.g: `gdt_init`)
- Use only well-known abbreviations (e.g: `APIC`, `VFS`)
