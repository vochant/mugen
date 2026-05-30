# testlib compatibility

This page summarizes how checkers, judgers, validators, and interactors relate to testlib-style calls.

mugen can reuse common testlib-style checkers, validators, and interactors. The following compatibility notes cover typical usage and caveats.

## Checker / Judger

The common testlib checker argument order is:

```text
checker input output answer
```

mugen's program judger/checker ABI uses the same convention:

```text
judger input output answer
```

Therefore an ordinary testlib checker can usually be used directly as `PT_JUDGER` (or as a program-based `PT_CHECKER` when appropriate). Return-code semantics match testlib: `0` means accepted, nonzero means rejected or the judger failed; logs keep the raw exit code for debugging.

If you set:

```cpp
std_config(OP_CHECKER_COMPATIBLE, false);
```

then program `PT_CHECKER` invocation changes to two arguments (`input output`), which is no longer compatible with the typical testlib checker `input output answer` ABI.
## Validator

Validators that read from standard input (the common testlib pattern) are supported. mugen invokes the validator with the input file redirected to stdin, for example:

```text
validator < input.in
```

Thus a validator following the testlib stdin convention can be used directly as `PT_VALIDATOR`. Exit code `0` indicates success; nonzero indicates validation failure or an error.

If you set:

```cpp
std_config(OP_VALIDATOR_BY_ARG, true);
```

then validator invocation changes to argv form (`validator input.in`), which is no longer the typical testlib stdin invocation pattern.
## Interactor

mugen's interactive runner is compatible with the simple testlib-style interactor that uses `input output answer` positional arguments (the in/out/ans format). mugen connects the two processes with pipes so that the interactor's stdout feeds the participant program's stdin and vice versa. Typical invocation looks like:

```text
interactor input output answer
program
```

Notes:

- mugen does not implement every testlib extension (for example, `result` files or `-appes`-style options are not supported). The supported mode is the simple three-argument interactor.
- The interactor and the participant must be provided as executables (function-style solutions are not supported for interactive runs).

---

mugen does not attempt to cover every testlib variant; the above covers common checker/validator/interactor usage patterns and preserves raw exit codes and logs when behavior is non-standard.
