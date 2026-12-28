# Gear Shifting Example in C, built with CMake

A state machine chooses one of four gears from the speed of a vehicle. `main.c`
calls it cyclically, passes the speed of a driving profile (accelerate, cruise,
brake, stop) with each call, and prints the time, the speed and the gear.

Time is simulated: the loop counts milliseconds and does not wait. The example
uses no operating system call, so it builds and runs the same with GCC, clang
and MSVC.

## Build and run

    cmake -S . -B build
    cmake --build build
    ./build/gear_shifting            (Windows: build\Debug\gear_shifting.exe)

The generated files are part of the example, so you can build it without the
code generator. After you change the model, you can generate the code again as
part of the build. To do that, name the folder that holds `codegen.jar`:

    cmake -S . -B build -DCODEGEN_PATH=/path/to/sinelabore
    cmake --build build

You can also set the environment variable `CODEGEN_PATH` instead. The command
the build runs is:

    java -cp "<CODEGEN_PATH>/*" codegen.Main -p ssc -l cx -o gear_shifting gear_shifting.xml

## Files

* `gear_shifting.xml`: the state diagram, with the states FIRST to FORTH. Open
  it in the built-in editor with `java -jar codegen.jar -p ssc -E gear_shifting.xml`.
* `gear_input.h`: the argument of the machine function, `GEAR_SHIFTING_INPUT_T`.
  It holds the event (`msg`) and the speed. `codegen.cfg` names it with
  `HsmFunctionUserDefinedEventParameter`, and `AdditionalMachineInclude`
  includes it. The guards in the model read the speed as `userData->speed`.
  The speed is therefore an input of each call, not data stored in the
  machine.
* `gear_shifting.c/.h`, `gear_shifting_ext.h`, `gear_shifting_dbg.h`: the
  generated code.
* `main.c`: the cyclic loop. It does three things in each cycle:
  1. It polls the timer service and passes each expired timer to the machine.
  2. It calls the machine with `GEAR_SHIFTING_NO_MSG` and the current speed.
  3. It prints a line every second, and whenever the gear changes.
* `CMakeLists.txt`: builds `main.c`, the generated code and the timer service
  from `../../lib/timer_service`. To use the timer service from another folder,
  set `-DTIMER_SERVICE=<folder>`.

## How the machine shifts

* **Shifting up** is a conditional transition, for example
  `userData->speed > FIRST2SECOND`. The machine takes it in the first call
  after the speed has passed the limit.
* **Shifting down** is checked every `GEAR_CH_DELAY` (2 s). In SECOND, THIRD
  and FORTH, `after(GEAR_CH_DELAY ms)` leads to a choice (`C_SECOND`, ...). The
  choice shifts down if `userData->speed < SECOND2FIRST` (and so on). On
  `else` it goes back into the same gear. Entering the gear again starts the
  timer again, so the machine checks the speed again 2 s later. Only the
  speed at the moment of a check counts. After any shift, the machine stays
  in the new gear for at least 2 s.

The output shows this. While the vehicle brakes, the machine leaves FORTH at
the first check below 30 km/h. It reaches FIRST two seconds after it has
reached SECOND.
