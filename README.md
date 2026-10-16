# A POSIX-style shell in C++

A small Unix shell written from scratch in C++23, built through the
[CodeCrafters "Build Your Own Shell"](https://app.codecrafters.io/courses/shell/overview) challenge.
Everything is in one file, [`src/main.cpp`](src/main.cpp) (~460 lines), using raw POSIX calls:
`fork`, `execv`, `pipe`, `dup2` and `waitpid`.

```text
$ echo "hello   world" 'single $HOME'
hello   world single $HOME
$ type ls
ls is /usr/bin/ls
$ echo one two | wc -w
2
$ ls /nonexistent 2> err.txt
$ sleep 5 &
[1] 3673
$ jobs
[1]+  Running                 sleep 5 &
```

## What it does

| Area | Supported |
| :--- | :--- |
| Builtins | `echo`, `exit`, `pwd`, `cd` (absolute, relative, `~`), `type`, `jobs` |
| Programs | Looks up executables on `$PATH` and runs them with `fork` + `exec` |
| Quoting | Single quotes, double quotes, and backslash escapes, following POSIX rules for what `\` escapes inside double quotes |
| Redirection | `>`, `1>`, `>>`, `1>>`, `2>`, `2>>` for builtins and external programs |
| Pipelines | Any number of stages (`a \| b \| c`), each stage its own process wired with `pipe` + `dup2` |
| Jobs | `cmd &` runs in the background; `jobs` lists them and reaps finished ones with `waitpid(WNOHANG)` |

## How it works

1. **Read** a line from stdin.
2. **Tokenize** it character by character, tracking single-quote, double-quote and escape state, so `'a  b'` stays one argument and `"\$"` becomes `$`.
3. **Split** on `|` into pipeline stages and pull redirection operators out of the argument list.
4. **Run**: builtins execute in the shell process with stdout/stderr temporarily `dup2`'d to the redirect target and restored afterwards; external commands are forked, redirected in the child, and `exec`'d. Pipelines create `n-1` pipes up front and close every unused end in each child, so readers see EOF.

## Build and run

Needs CMake 3.13+, a C++23 compiler and `libreadline-dev` (linked by the CMake file).

```sh
cmake -S . -B build
cmake --build build
./build/shell
```
