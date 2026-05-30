# Overview

This page explains what mugen is for, what it is not for, and how projects are usually laid out.

## What mugen is

mugen is a small header-based toolkit for writing data generators and local generation pipelines.

It provides:

- Simple input/output helpers for writing `.in`, `.out`, and `.ans` files.
- Config-file parsing for batch test generation.
- Random and utility helpers for common generator code.
- A lightweight process runner for trusted programs.
- A standard workflow for:
  - generating input,
  - validating input,
  - running the standard solution,
  - checking the answer,
  - running additional solutions,
  - judging generated outputs with a checker/judger.

A typical use case is:

```text
source/problem/
  gen.cpp
  std.cpp
  problem.config
```

Run the generator, and mugen writes final data to:

```text
data/problem/
  problem1.in
  problem1.ans
  problem2.in
  problem2.ans
  ...
```
## What mugen is not

mugen is **not** a judge sandbox.

It does not try to fully protect against malicious programs. In particular, it does not provide a strict syscall sandbox, hard RSS memory limit, cgroup isolation, seccomp filtering, Windows Job Object isolation, or complete process-tree control.

The process runner is intended for trusted programs, such as your own standard solution, validator, checker, and local stress-test programs. It includes timeout handling so accidental infinite loops do not block the generation process forever, but it is not meant to replace a real online judge runner.
## Recommended source layout

Recommended paths are:

```text
source/problem/
```

or, when a contest has multiple rounds or groups:

```text
source/round/problem/
```

For example:

```text
source/
  round1/
    a/
      gen.cpp
      std.cpp
      a.config
    b/
      gen.cpp
      std.cpp
      b.config
```

Generated and installed data should be placed under:

```text
data/name/
```

where `name` is the problem name.

For example, problem `a` should output to:

```text
data/a/
```

mugen is intended to be small and hackable. It assumes one active problem per generator process and uses global state for the active problem name, workflow, registered generators, and standard workflow components.

This is convenient for ordinary problem-setting scripts, but it is not designed for running multiple independent problems concurrently in one process.
