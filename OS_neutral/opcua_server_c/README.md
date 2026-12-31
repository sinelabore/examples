# An OPC UA server with state machines and activities

This example is a small OPC UA server in C for Windows, macOS and Linux. OPC UA is a protocol that machines and
devices use to offer their values to other programs, for example to a control system. Such a program is
called a client. With this server a client can

- look through the values of a device and read them,
- change the values that are meant to be changed, such as a set point,
- subscribe to values, so that the server reports every change.

Clients log in with a name and a password. The connection can be encrypted.

The example device is a water tank with a pump, which the program simulates. You can replace it by your own
device in one file.

[SinelaboreRT](https://www.sinelabore.com) generates a large part of the C code from three state machines and
about 45 activities. The generated code is included, so you do not need the generator to build the server.

## Try it

You need CMake and a C compiler. Everything else is included.

    cmake -S . -B build
    cmake --build build
    ./build/opcua_server

With Visual Studio, enter this in the "Developer Command Prompt":

    cmake -S . -B build
    cmake --build build --config Release
    build\Release\opcua_server.exe

The other commands on this page are for macOS and Linux; on Windows, use the name of the program as above.

The server now waits at `opc.tcp://127.0.0.1:4840`. Only programs on the same computer can reach it. Stop it
with Ctrl-C.

You also need an OPC UA client. The Prosys OPC UA Browser and UaExpert are two graphical ones.

1. Enter the address `opc.tcp://127.0.0.1:4840` in the client and connect.
2. The client shows the certificate of the server and asks whether you trust it. Accept it.
3. Log in as `MyEngineer` with the password `all-rights`.
4. Open `Objects` and then `Tank`. `Level` changes all the time, because the tank leaks and the pump fills it.
5. Write a number from 10 to 90 to `LevelWanted`. The pump then fills the tank up to this level, or waits
   until it has dropped to it.

The unit of a value is not part of the value. Open the node `Level`, and you find it below, in
`EngineeringUnits`.

`Temperature` has no value for two seconds in every minute. This is on purpose: it shows what a client gets
from a broken sensor.

### Options

    ./build/opcua_server [-l address] [-e | -n] [-t] [-p folder] [port]

| Option | Meaning |
| --- | --- |
| `-l address` | Other computers can reach the server at this address, see [In the network](#in-the-network). |
| `-e` | Only encrypted connections are possible. |
| `-n` | Unencrypted connections stay possible together with `-l`. |
| `-t` | The server prints every transition of the state machines and every step of the activities. |
| `-p folder` | The certificates are in this folder instead of `pki`. |
| `port` | The server uses this port instead of 4840. |

## Your own device

These files in `src/device` are meant to be changed. Leave the other folders as they are; then you can
take over a new version of the server easily.

| File | What it decides |
| --- | --- |
| `device.c`, `device.h` | Which values there are, and the names of the device and its manufacturer |
| `userhandling.c` | Who may log in, and who may write |
| `clienthandling.c` | Which client programs may connect with encryption |
| `securitylog.c` | What happens with messages about logins and refused clients |

### Values

In `device.c` you do three things:

    static double level;                                        /* 1. Declare a variable for each value. */

    void updateDevice(void) { level = readLevelSensor(); }      /* 2. Fill the variables. */

    const NODE_T deviceNodes[] = {                              /* 3. Describe what clients see. */
        OBJECT(100, TOP, "Tank"),
        VAR_DOUBLE(102, 100, "Level", &level, .unit = UNIT_LITRE, .low = 0, .high = 100),
    };

Each line of the table has a number of your choice, the number of its parent, a name and a variable. `TOP`
means that the node has no parent in your table. The numbers must be below 1000000000. Clients remember
them, so do not change a number later.

The table can contain these lines:

- `OBJECT` and `FOLDER` group other lines.
- `PROPERTY` is a fixed text, for example a serial number.
- `VAR_...` is a value that clients can read. There is one for each type: `BOOLEAN`, `SBYTE`, `BYTE`,
  `INT16`, `UINT16`, `INT32`, `UINT32`, `INT64`, `UINT64`, `FLOAT`, `DOUBLE`, `STRING` and `DATETIME`.
- `SET_...` is a value that clients can also write. It has the same types.

You can add more information at the end of a line:

| Addition | Meaning |
| --- | --- |
| `.description = "text"` | A text that explains the value |
| `.unit = UNIT_BAR` | The unit. `src/server/units.h` lists the usual ones and explains how you add your own. |
| `.low = 0, .high = 10` | The usual range of the value. A client uses it to scale a bar or a curve. It does not limit the value. |
| `.count = 4` | The variable is an array of four values. |
| `.status = &variable` | A status code from `src/server/ids.h`. With `BadSensorFailure`, clients get this code instead of a value. |
| `.min = 10, .max = 90` | Only for `SET_...`: the server refuses numbers outside these limits. |
| `.changed = function` | Only for `SET_...`: the server calls this function after a client has written the value. |

The function in `.changed` finds the new value in the variable. It returns `Good` to accept the value. If it
returns another status code, the client gets this code, and the variable gets its old value back.
`onResetStarts()` in `device.c` is an example.

Please note two rules:

- `updateDevice()` and the functions in `.changed` must not wait, because the server does one thing after the
  other for all clients. If a sensor is slow, read it elsewhere and only copy the last value here.
- The variable of a `SET_STRING` must be an array, such as `char place[32]`. The server refuses longer texts.

The compiler reports a variable of the wrong type. The server checks the rest of the table when it starts, and
it stops if something is wrong:

    node 2:200 "Pump" has a parent that does not exist

Also change the names in `device.h` before you start the server for your device the first time, because they
become part of its certificate.

### Users

| User | Password | Rights |
| --- | --- | --- |
| `MyReader` | `read-only` | May read and subscribe |
| `MyEngineer` | `all-rights` | May also write |

These passwords are public. **Replace `userhandling.c` before you use the server for a real device.** The
server calls two functions in it: `findUser()` when somebody logs in, and `mayWrite()` before each value is
written. `userhandling.h` describes them.

After five wrong passwords the server refuses every login for a while and then allows one more attempt every
ten seconds. This applies to all clients together. Clients that are already logged in are not affected.

### Security log

The server prints a line when somebody logs in or is refused, when somebody writes without the right to do so,
and when a session ends:

    security 2026-12-29T08:57:37Z login refused: wrong name or password, session 8, user 0, name "somebody"

Replace `securitylog.c` if you want to store these messages or show them on a display.

## In the network

    ./build/opcua_server -l 192.168.0.5 # Clients reach the server at this address of your computer.
    ./build/opcua_server -l 0.0.0.0     # Clients reach the server at every address of your computer.

With `-l` the server only accepts encrypted connections. If you add `-n`, unencrypted ones are possible as
well. Then everybody in the network can read the values, and an attacker can even change them. Passwords are
always encrypted, with or without `-n`.

Use the name of the computer in the address if your network knows it, for example
`opc.tcp://MyHost.local:4840`. An address with numbers works too, but some clients then warn you, because the
certificate contains the name and not the number.

If a client cannot connect, check whether a firewall on the computer blocks port 4840.

### Certificates

For an encrypted connection the server and the client identify themselves with certificates.

**The certificate of the server** is made when you start the server for the first time:

| File | Content |
| --- | --- |
| `pki/own/certificate.der` | The certificate, which every client gets |
| `pki/own/private/key.pem` | The private key. Never give it to anybody. |

Only the user who has started the server can read the private key, on Windows also the administrators.

A client asks you once whether you trust this certificate. In a real installation, compare the fingerprint
that the client shows with the right one:

    openssl x509 -inform DER -in pki/own/certificate.der -noout -fingerprint

The certificate is valid for five years. The server does not warn you before it expires. To get a new one,
for example after you have changed the name of the computer, stop the server, move the folder `pki/own`
away and start the server again. All clients then have to trust the new certificate.

**The certificate of the client** is checked by the server. The example accepts every client that has a valid
certificate. **Replace `clienthandling.c` before you use the server for a real device.** If `acceptClient()`
returns `false`, only the clients in the folder `pki/trusted` can connect. The server then tells you what to
do with a new client:

    unknown client urn:office:ProsysOPC:UaBrowser, fingerprint 0123456789abcdef0123456789abcdef01234567
      to trust it: mv "pki/rejected/0123456789abcdef0123456789abcdef01234567.der" "pki/trusted/"

On Windows the server prints a `move` command instead. Compare the fingerprint with the one in the client, run
the command and connect again. You do not have to
restart the server.

## Limits

| What | How many |
| --- | --- |
| Clients that are logged in at the same time | 3 |
| Subscriptions of each client | 2 |
| Monitored values of all clients together | 100 |
| Fastest report of a change | every 100 ms |
| Values in one read or write request | 100 |
| Units and ranges in your table together | 64 |

Clients that lose their connection keep their place until their session times out. This takes between one second
and ten minutes; the client chooses the time.

The server covers the functions of the OPC UA profiles Nano and Micro. It has not been checked with the
official test tool of the OPC Foundation. It has no alarms, no methods and no history of values.

## Before you use it for a real device

- Replace the users, the check of the clients and the names in `device.h`.
- Always use encryption.
- Remember the values that clients have written. The server forgets them when it stops.
- Make sure that the clock of the computer is right, for example with NTP. The server uses it for the time
  stamps, but it does not check it.
- Plan how you replace the certificate before it expires.
- Limit the output. The server prints several lines for every connection, even without `-t`.

The folder `src/platform` contains everything that depends on the operating system: the sockets, the clocks, the
files and the random numbers. There is one file for macOS and Linux and one for Windows. If you want to use the
server on another system, write such a file for it; `platform.h` describes the functions.

## How it works

![The parts of the server, and which of them are generated](layers.svg)

There is one state machine for each connection, one for each session and one for each subscription. They
decide which message is allowed at the moment, and what happens after a timeout. The activities carry out what
is done without waiting, for example one service of OPC UA. The code written by hand reads and writes bytes,
encrypts, finds nodes and stores values.

This is the state machine of a connection:

![The state machine of a connection](generated/opcua.svg)

The other two are [session.svg](generated/session.svg) and [subscription.svg](generated/subscription.svg).
[DESIGN.md](DESIGN.md) describes which part of the code does what, and why it was built this way.

The three state machines and the activities are in one model file, `model/opcua_server.xml`, as three classes. You
can open it with SinelaboreRT and change it. This needs a version that supports several classes in a file. The
target `generate` then writes the folder `generated` again. It needs Java and `CODEGEN_PATH`, the folder that
contains `codegen.jar`:

    cmake -S . -B build -DCODEGEN_PATH=/path/to/sinelabore
    cmake --build build --target generate

The trial version of the generator cannot do this, because the model has more than 25 transitions.

## Licence

The file [license.txt](../../license.txt) applies to this example. The folder `lib` contains Mbed TLS and a timer
service, which have licences of their own. The standard nodes in `generated/standard_nodes.c` come from the OPC
Foundation; the file contains their licence.
