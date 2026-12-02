# Advent of Code 2026

### Back to C, because apparently I missed segfaults.

## The usual house rules

- Input comes in on `stdin`.
- Answers go out on `stdout`.
- Debug output and existential dread go to `stderr`.
- Memory is freed. Usually.
- Compiled as `gnu99` with `-Wall -Wextra` and sanitizers, because confidence is
  not a testing strategy.

### Some new features

- `aoc.h` is a small framework with some common utilities for all solutions.
- The build system is based on one Makefile rule, and now I've added some `just` wrappers for QoL.

## Layout

```text
.
├── aoc.h          # shared macros, ASSERT/DIE, and DEBUG_LOG
├── dayNN.c        # one self-contained solution per day
├── dayNN.test     # the sample input
├── Makefile       # builds executables to build/dayNN
└── justfile       # even quicker commands I actually type
```

## Quick start

```bash
nix develop          # or let direnv load the flake

make                 # build every day into build/
just build day1      # build day 1
just run day1        # build and run day 1... Usually waits for stdin, so feed it.
just test day1       # run day 1 against day1.test
```

Or skip the wrapper and feed it directly:

```bash
./build/day1 < day1.input
```

______________________________________________________________________

###### 2026 | germansc
