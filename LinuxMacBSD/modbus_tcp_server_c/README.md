# A Modbus TCP server: a state machine that waits, activities that work

This example is a small Modbus TCP server. [SinelaboreRT](https://www.sinelabore.com) generates
its C code from one model with two kinds of diagrams:

- The **state machine** does everything that waits: for a client, for the next bytes, for a
  timeout. Every client has its own instance of it, up to eight at a time.
- **Activities** do everything that runs through in one go: check a request, read or write
  registers, build the reply. Each one is the body of an operation, which the state machine or
  another activity calls like any other C function.

The server has all four kinds of Modbus data:

| | A client reads and writes | A client only reads |
| --- | --- | --- |
| 16 bits | 100 holding registers (functions 3, 6, 16) | 2 input registers (function 4) |
| One bit | 100 coils (functions 1, 5, 15) | 2 discrete inputs (function 2) |

It answers a wrong request with the exceptions 1, 2 and 3.

![The state machine](generated/modbus.svg)

## Run it

You need `make`, a C compiler and, for the client, Python 3. The generated code is in `generated/`.

```sh
make
./modbus_server                         # 127.0.0.1, port 1502
```

In a second terminal:

```sh
python3 test/client.py read 5 3         # registers 5 to 7
python3 test/client.py write 5 42
python3 test/client.py read 5
python3 test/client.py read 99 2        # error: illegal data address
python3 test/client.py input 0 2        # the input registers 0 and 1
python3 test/client.py coils 5 12       # coils 5 to 16
python3 test/client.py set 0 1          # switch coil 0 on; several values set several coils
python3 test/client.py discrete 0 2     # the discrete inputs 0 and 1
```

Each kind has its own addresses from 0:

| Data | Address | Value |
| --- | --- | --- |
| Holding register | 0 to 99 | at the start 1000 plus the address |
| Input register | 0 | seconds since the server was started |
| Input register | 1 | replies sent so far |
| Coil | 0 to 99 | at the start every third one is on: 0, 3, 6 ... |
| Discrete input | 0 | changes every second |
| Discrete input | 1 | follows coil 0, like the contact of a relay |

Some clients count from 1, or show 40001 for the first holding register and 30001 for the first
input register.

The server prints each change of state, with the number of the instance, its `inst_id`. Here a second
client connects while the first one is in the middle of a request:

```
[0] Disconnected -> Idle
[0] Idle -> Header
[1] Disconnected -> Idle
[0] Header -> Body
[0] Body -> Idle
```

With `./modbus_server -t` it also prints the trace, in the words of the model: each transition taken
and the way through the activities. This is `read 5 2`, from the last byte on:

```
[0]     handleRequest
[0]     handleRequest: which function?[functionCode == 3U]
[0]     readRegisters
[0]     readRegisters: valid?[else]
[0]     readRegisters: in range?[else]
[0]     readRegisters: more?[i < quantity]
[0]     readRegisters: more?[i < quantity]
[0]     readRegisters: more?[else]
[0]     readRegisters: end
[0]     handleRequest: done?[else]
[0]     handleRequest: end
[0]   evData[received == wanted]
[0] Body -> Idle
```

Any other Modbus TCP client works as well. Set its port to 1502: the standard's port 502 often
needs administrator rights.

**Modbus TCP has no login and no encryption.** The server therefore listens on 127.0.0.1 only.
Think about who can reach it before you change that.

## Why a state machine?

TCP delivers a stream of bytes, not telegrams. A request may arrive in pieces, and two requests may
arrive together. A server that expects one `recv()` to return one request works on the desk and
fails in the field.

Here the machine says how many bytes it wants next, in the attribute `wanted`, and `src/main.c`
never reads more than that:

| State | Waits for | Then |
| --- | --- | --- |
| `Idle` | 1 byte, for as long as it takes | a request has begun |
| `Header` | the 7 bytes of the header | the choice checks them; a wrong one closes the connection, because nobody knows where the next request begins |
| `Body` | the rest; the header says how much | `handleRequest()` answers, and the server is `Idle` again |

`Header` and `Body` lie in `Receiving`, whose `after(2s)` ends the connection if a request stays
incomplete. The rule is drawn once and holds for both. In the same way, `closeConnection()` is the
exit action of `Connected`, so no way out can forget it.

## Many clients, one model

The model describes one connection. For eight clients, `src/main.c` has eight instances of the
machine, each with its own state, request and reply in a `MODBUS_INSTANCEDATA_T`:

- `poll()` watches all sockets, and the event goes to the instance of the client that caused it.
- The machine passes its number to the functions of `main.c`, `closeConnection(instanceVar->inst_id)`,
  so they know which socket is meant.
- The timer service tells whose timer has expired. A client that stops in the middle of a request
  loses its own connection after two seconds, and the others notice nothing.

There are no threads. The loop hands over one event after the other, and a request is answered
before the next event is looked at, so the registers all clients share need no lock. In return, nothing
may wait. The sockets are therefore non-blocking, and a client that does not read its replies is
disconnected when its buffer is full.

A ninth client waits until another one leaves; `CLIENT_MAX` is the limit.

### With one thread per client

The model and the generated code stay as they are: the generated functions keep all their data in the
instance they are given. What changes is hand-written, in `src/main.c`:

- **Threads:** the main thread only accepts clients and starts a thread for each. That thread has the
  loop with `poll()`, `readClient()` and `pollTimers()` for its own connection. Only this thread ever
  calls `modbus()` for its instance.
- **One lock for the data:** hold a mutex in `dispatch()` around the call of `modbus()`, and in the main
  thread around the updates of the input registers and discrete inputs. A lock inside `storeRegister()`
  is not enough: a client could then read two registers of which another one has written only the first.
- **Timers:** give each thread its own `TS_SERVICE_T` with its own table. The timer service has no lock.
- **Free places:** the main thread looks for a free connection while others are being closed. It needs
  the same mutex for that; `closeConnection()` runs inside `dispatch()` and has it already. Use a
  place again only after its thread has ended.
- **The end:** tell all threads to stop and wait for them with `pthread_join()`.

Leave the sockets non-blocking. `sendReply()` runs while the lock is held, and a client that does not
read its replies would otherwise stop all the others.

For this server it is not worth it: no request has to wait for anything, and with the lock only one is
handled at a time anyway. Threads pay off when a request has to wait for something, such as a slow
device. Then that waiting must happen outside the lock.

## The activities

`handleRequest()` picks the function and sends the reply. If a function reports a problem, the reply
becomes an exception:

![The activity handleRequest](generated/handleRequest.svg)

`readRegisters()` checks the request, then appends one register after the other. The functions 3 and
4 differ only in where the values come from, so both call it, with the kind of register as
parameter, an enum of the model:

![The activity readRegisters](generated/readRegisters.svg)

The generator turns the edges into conditions and loops:

```c
	} else {
		putU8(&instanceVar->reply, (uint8_t)(2U * quantity));
		while (i < quantity) {
			putU16(&instanceVar->reply, kind == InputRegisters ? readInputRegister(address + i) : readRegister(address + i));
			i++;
		}
		readRegisters_result = NoProblem;
	}
```

`readBits()` does the same for coils and discrete inputs. A client may ask for any coils, 12 from
address 5 for example. The reply packs eight of them into a byte, and the first one asked for is
always bit 0 of the first byte. So the loop has two decisions of its own, one for the bit and one for
the complete byte:

![The activity readBits](generated/readBits.svg)

The generator's option `-Trace` adds the calls behind `./modbus_server -t`:
`modbusTraceEvent(inst_id, evt)` for a transition, `modbusTraceActivity(inst_id, id)` where an
activity starts, takes a branch or ends. You write the two functions, here in `src/main.c`; the texts
are in `generated/modbus_trace.c`. The test uses the same calls to check that it has taken every
transition and every branch of every activity.

The model says `reply`, the code `instanceVar->reply`: that is `AddInstanceVarToAttributes=yes` in
`model/codegen.cfg`.

## Your own data

The activities know the data only through the functions of `src/registers.h`. To serve your own, change
`src/registers.c`; the state machine and the activities stay as they are. As an example, a Raspberry Pi
with a card of 8 digital inputs and 8 relays:

1. **Sizes:** set the defines `COIL_COUNT` and `DISCRETE_INPUT_COUNT` to 8 in the model, and run
   `make generate`. The activities check every address against them.
2. **Outputs are coils.** Keep the value and switch the relay; `readCoil()` returns the value kept.
   `relaySet()` stands for the function of your card:

   ```c
   void storeCoil(uint16_t address, bool on) {
       setBit(coils, address, on);
       relaySet(address, on);
   }
   ```

3. **Inputs are discrete inputs.** Read the card in the loop of `main()`, and store each input with
   `updateDiscreteInput()`. This replaces the two inputs of the demo, `INPUT_BLINK` and
   `INPUT_FEEDBACK`. The loop runs at least every 50 ms.
4. **Analog values** go the same way: measured values into input registers, setpoints into holding
   registers.

Mind these points:

- **Start:** `registersInit()` switches every third coil on, for the demo. With real relays, set all of
  them to off there, the card included.
- **Lost connection:** the outputs stay as they are when a client leaves. If they must go off, add that,
  for example in `closeConnection()` when the last client has left.
- **Slow cards:** an access over I²C or SPI holds up all clients while it lasts. So read the inputs in
  the loop, not in `readDiscreteInput()`.
- **Tests:** `make test` expects the sizes and the values of the demo. Adapt it to yours.

## Files

| Folder | Written by | Holds |
| --- | --- | --- |
| `model/` | you | `modbus.xml`, the state machine and the activities; `codegen.cfg`, the generator's settings |
| `generated/` | the code generator. **Never edit.** | the C code and the drawings |
| `src/` | hand | `main.c`, the sockets; `adu.c`, the bytes of a telegram; `registers.c`, the data, see [Your own data](#your-own-data) |
| `test/` | hand | `protocol_test.c`, the machine without a network; `client.py`, a client and a self-test |
| `check/` | the code generator, `make check` | `modbus_tests.csv`, the test routes |

The timer service behind `after(2s)` is the one of these examples, `../../lib/timer_service`.

## Change the model

Open it in the built-in editor. The activities are below the operations in the tree:

```sh
export CODEGEN_PATH=/path/to/sinelaboreRT/bin    # the folder of codegen.jar
(cd model && java -cp "$CODEGEN_PATH/*" codegen.Main -p ssc -E -l cx -o ../generated/modbus modbus.xml)
```

Activities need version 8.7 or later. Then generate, check and test again:

```sh
make generate     # the code and the drawings
make check        # model check and reachability search (codegen -c2)
make test         # the machine without a network, then the server with the client
```

`make check` finds that the machine can reach all its states and take all its transitions. It also
reports M1036, a hint: the guard `received == wanted` is tested before the action `readHeader()`
runs. That is what this model wants; the choice behind it then tests what `readHeader()` has read.

`make test` sends each request in pieces of every size, from single bytes to all at once.

## What it leaves out

- A client that connects and sends nothing keeps its place for as long as it likes. Eight of them keep
  everyone else out.
- It has no other functions, such as 23 (write and read registers in one request) or 43 (identify
  the device).
- It ignores the unit id and returns it, as a server without a serial line behind it does.

The rules come from the *MODBUS Application Protocol Specification* and the *MODBUS Messaging on
TCP/IP Implementation Guide*, both free at [modbus.org](https://www.modbus.org).
