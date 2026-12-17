# Python 0.9.1

- Keep this checkout based on the 0.9.1 release preserved in `history/shar/`.
  The standard interpreter builds from the checked-in sources with no
  downloads. The platform-specific module options live in `src/Makefile`.
- Run `make` from the repository root and start `./src/python`. The
  default module path includes the checkout's `lib/`. `PYTHONPATH`
  overrides it at runtime. Use `make clean` before rebuilding with a
  different compiler, flags, or `DEFPYTHONPATH`.
- The REPL uses GNU Readline for session history and `dir()` completion.
  Test `import path`, then `path.` and Tab in a terminal. Try `path.cat?`
  and `len??`. `src/source.awk` reads the definitions and sends full
  source to `$PAGER` (default `more`). Keep these commands in the REPL.
  Use `make clean && make RL_LIBS=` for the original plain prompt.
- Run `make check` to import the original `lib/testall.py` in a
  temporary directory. The suite uses a fixed filename, `@test`.
- Edit `src/Grammar` to change the parser. Run `make python_gen`, then
  run the resulting `src/python_gen` with the path to `src/Grammar`
  from a scratch directory. Compare the generated `graminit.c` and
  `graminit.h` with the checked-in tables and retain their copyright
  notices when applying changes.
- Integer objects store C `long` values. Check multiplication against the
  bounds of that type. The build uses GNU89 for the original function
  definitions and `-fwrapv` for the original signed overflow checks.
