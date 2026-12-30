# What isn't constexpr

Everything in Headstart works in a constant. This page lists the exceptions, each with what stands
in the way. A test notices when one of them becomes possible.

| What | Where | Why |
|---|---|---|
| `bit_cast` | GCC 10 | it has no `__builtin_bit_cast`, and nothing else can do it in a constant |
| `<` and `<=>` with a NaN, and what uses them, such as `partial_order` | GCC 10 and 11 | they refuse every such comparison in a constant but `==` and `!=` |
