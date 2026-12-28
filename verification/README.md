# Verification examples

Three small models from the [Verify and test](https://www.sinelabore.de/docs/state_machines/verify_and_test/)
pages. They need no compiler: `make` runs the code generator.

| Folder | What it shows |
| --- | --- |
| `blinker` | `-c` reports 100 %. `-c2` finds that `LedOff` is never reached (M1024, M1074): Blinking ends after 2 s, so the 5 s timer never fires. `make c` vs `make c2`. |
| `dead_end` | Two regions, each ending in a state with no way out. M1075. |
| `microwave_overlap` | Two `evPwr` guards in Cooking overlap at 401 W (M1078). The generated C tests `pwr >= PWR_MEDIUM_W` first, so high power is never set. |

`codegen.cfg` sets `CheckGuardsWithSolver=yes`. Put the Z3 jar of your platform
(`z3-<version>-<platform>.jar` from the [Z3 releases](https://github.com/Z3Prover/z3/releases))
next to `codegen.jar`. Without it the check is skipped (M1081) and `-c2` still runs.

```sh
export CODEGEN_PATH=/path/to/sinelaboreRT/bin
cd blinker && make
```
