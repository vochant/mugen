# Generation, evaluation, and limits

This page describes how to generate all cases and what `timelimit` / `memorylimit` mean.

## Generating all cases

With a fixed generator:

```cpp
each_eval_with(c, _in, _ans, gen_case);
```

With config-selected named generators:

```cpp
add_gen("small", gen_small);
add_gen("large", gen_large);

each_eval_with(c, _in, _ans);
```

The named-generator form reads one generator name from config for every case.
## Time and memory checks

Set time limit:

```cpp
timelimit(1000); // milliseconds
```

Set memory check:

```cpp
memorylimit(262144); // KiB
```

`timelimit` is a wall-time check. The process may be killed after an internal grace period to prevent accidental infinite loops from blocking generation forever.

`memorylimit` is not a hard sandbox memory cap. It checks the peak memory reported by the operating system after the program exits. It is meant for diagnostics and local generation, not for enforcing judge-grade memory isolation.
