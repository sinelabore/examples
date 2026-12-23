# TCP: from the state diagram of RFC 9293 to running C code

Every TCP connection follows a state machine, and the standard draws it: Figure 5 of
[RFC 9293](https://www.rfc-editor.org/rfc/rfc9293.html#section-3.3.2). This example models
that figure, plus selected rules of section 3.10, as a UML state machine.
[SinelaboreRT](https://www.sinelabore.de) generates C code from the model, and the code talks
to a TCP that knows nothing of it: the one of your operating system. Connect to it with `nc`,
exchange a line, close the connection, and watch every segment and every step of the state
machine as it happens.

![The TCP connection state machine, drawn by SinelaboreRT from the model](generated/tcp.svg)

*SinelaboreRT drew this diagram from `model/tcp.xml`, the same model it generates the C code
from.*

## What it shows

This example is meant for learning. It demonstrates the power of state machines to model
complex behaviour using guarded, unguarded and timed transitions, and how SinelaboreRT turns
such a model into code you can check, test and run.

**A real protocol in one diagram.** The handshake, two ways of closing, resets, retransmission
with back-off, and TIME-WAIT fit into 13 states, two of them superstates, and 7 choices. The
names are the RFC's: the event `evRcvSyn` is Figure 5's "rcv SYN" (a SYN is received), the
action `sndSynAck()` its "snd SYN,ACK" (a SYN,ACK is sent). Hold the diagram next to the
standard and compare them arrow by arrow.

**Hierarchy states a rule once.** RFC 9293 lists, state by state, what ABORT does and what a
reset from the other end does. Written per state, that takes twenty transitions; the model
needs five. The superstate Open holds the common reaction for every state with a TCB,
the superstate Connected adds the RST that five of them must send, and Listen and SynRcvd,
which answer a reset in their own way, say so themselves.

**Timers are part of the model.** TIME-WAIT is `after(240s)`. Retransmission is one named
timer, `rtoTimer: after(TCB->rto ms)`, whose duration is known only at run time. The model
starts, restarts and stops it as RFC 6298 prescribes, and when it expires, a choice decides
between sending again and giving up. The generated code starts and stops the timers; the
hand-written code only polls the timer service.

**Code and drawing are generated.** SinelaboreRT generates plain C, `tcp.c` and three
headers, and the drawing above; nobody edits either. They meet the hand-written code in three
places only: one call into the machine, the actions the machine calls, and the queries its
guards ask. Events carry parameters (OPEN brings the addresses and ports), and the
connection's data, the TCB, lives in the machine's instance: one instance, one connection.

**Checked before it meets a network.** `make check` has the generator search every reachable
configuration of the machine. It finds 11, takes all 58 transitions, and writes 48 test routes
that cover them. With the Z3 solver it also works out, for each guard on a route, values that
make the machine take it; for the branch that gives up after a timeout, these are no tries left
and data still outstanding. `make route-test` replays every route on the generated machine with
those values, on a clock of its own: the 240 s of TIME-WAIT take no time at all. Change the
diagram, and `make check` writes the routes for the new machine; no route is written by hand.
The tests written by hand take fewer than half of the transitions; the routes take every one,
the retry limits, ABORT and a reset included ([Appendix B](#appendix-b-tests-and-checks)).
The generator also notes each place where an inner state overrides a transition of its
superstate, and with Z3 it tells when, so that no override is an accident.

**And then it meets a real TCP.** Over a virtual network interface, the machine talks to the
TCP of macOS or Linux. Here it opens a connection:

```
client: connecting to 10.200.0.1:7001
   Closed --evActiveOpen--> SynSent
-> SYN      seq 0               10.200.0.2:50419 > 10.200.0.1:7001
<- SYN,ACK  seq 0    ack 1      10.200.0.1:7001 > 10.200.0.2:50419
   SynSent --evRcvSynAck--> Established
-> ACK      seq 1    ack 1
```

`->` is a segment the state machine sends, `<-` one it receives; the indented lines are its
steps. A self-test runs connections in both directions, then loses segments on purpose and
checks that the machine sends them again. Here a mistake in the model shows: the routes come
from the model and agree with it, right or wrong, but the TCP of the operating system knows
nothing of the model.

**If you design protocols.** Figure 5 leaves much to the RFC's text: what happens to data, to
ABORT, to a reset, to a lost segment. In this model those rules are arrows and guards too, and
this README names the section of the RFC each comes from. The hand-written C does what C is
good at: checksums, sequence numbers, buffers. To change how the protocol behaves, change the
diagram; `make generate` and `make check` bring the code, the drawing and the test routes
along, and `make route-test` runs the new routes.

Only a subset of TCP is modelled to not overwhelm the reader with too many details: one
connection, IPv4, no options, no congestion control.
[Appendix C](#appendix-c-what-a-real-tcp-does-as-well) lists what a full TCP does as well. If
SYN, ACK and FIN are new to you, [Appendix A](#appendix-a-the-tcp-you-need) explains the bit
of TCP you need.

## How it is built

RFC 9293 section 3.10 sorts what happens to a TCP into three kinds of events. Each is a way
into the machine:

```
    user calls               arriving segments            timeouts
    OPEN SEND CLOSE ABORT    from the virtual interface   the timer service
          |                          |                          |
          +-------------- connection.c: events -----------------+
                                     |
                                     v
                     tcp()  - generated from model/tcp.xml
                       |                       |
                       v                       v
                     tcb.c: the actions        queries.c: what the guards ask
                     sndSyn()  sndAck() ...    unacked()  unsent() ...
                       |
                       v
                     segment.c -> the virtual interface -> the host's own TCP
```

The interface is a point-to-point link: the host is 10.200.0.1, the state machine
10.200.0.2 (`src/tun.h`).

![tcpdemo, the virtual interface and the host's own TCP on one computer](setup.svg)

### Folders and files

| Folder | Written by | Holds |
| --- | --- | --- |
| `model/` | you | `tcp.xml`, the state machine; `codegen.cfg`, the generator's settings |
| `generated/` | the code generator, `make generate`. **Never edit.** | `tcp.c` and `tcp.h`, the machine; `tcp_ext.h`, the events; `tcp_dbg.h`, the names of states and events; `tcp.svg`, the drawing |
| `check/` | the code generator, `make check` | `tcp_tests.csv`, the test routes and the values of their guards, which `make route-test` replays; `tcp_tests.xlsx`, the same as a workbook (not kept in git) |
| `src/` | hand | everything around the machine, below |
| `lib/timer_service/` | a copy of `lib/timer_service` from the SinelaboreRT examples (MIT) | the timer service behind `after()`: 2 MSL and the retransmission timeout |
| `test/` | hand | the protocol test and the self-test, see [Appendix B](#appendix-b-tests-and-checks); nothing in `src/` knows of them |
| `test_routes/` | hand | `route_test.c`, which replays the test routes of `check/` on the generated machine, with stubs for the actions and the queries |

| `src/` | Its job |
| --- | --- |
| `tcb.h`, `tcb.c` | The TCB of RFC 9293 section 3.3.1 and the **actions the machine calls**: `createTcb()`, `sndSyn()`, `sndAck()`, `deliverData()`, ... |
| `queries.c` | The **queries the guards ask**: `unacked()`, `unsent()`, `retriesLeft()`, ...; each reads the TCB |
| `connection.h`, `connection.c` | Turns everything that happens into **events for the machine**: the user calls OPEN, SEND, CLOSE, ABORT; the arriving segments; the timeouts |
| `app.h`, `app.c` | The application: an echo server and a client, written against `connection.h` as against a socket API |
| `main.c` | The command line: `tcpdemo server` or `tcpdemo client` |
| `segment.h`, `segment.c` | TCP segments in IPv4 packets: the headers and the checksums |
| `tun.h`, `tun_macos.c`, `tun_linux.c` | The virtual network interface |
| `trace.h`, `trace.c` | What the program prints |

### Where generated and hand-written code meet

- **Into the machine:** `tcp(&machine, &message)`, in `dispatchMessage()` of `connection.c`.
  A message is an event and, for the two OPEN events, their parameters (`TCP_MSG_T`).
- **Out of the machine:** the actions declared in `tcb.h`, which the model's `<ssc:Header>`
  makes the generated `tcp.c` include. Each gets the connection's TCB, which lives in the
  machine's instance data: `sndSyn(TCB)`.
- **Questions of the machine:** the queries its guards ask, declared by the model
  (`<ssc:Operations>` in `tcp.xml`) and answered by `queries.c` from the TCB. The generated
  `tcp.h` declares them, and the generated code passes each the machine's instance:
  `unacked(instanceVar)`.

The hand-written code keeps to three rules:

- **It validates; the machine decides.** `connection.c` checks a segment's addresses,
  checksums, sequence numbers and flags, the way section 3.10.7 does, and says what it
  carries. `tcb.c` keeps the numbers, the peer window and the buffers, and builds segments.
  The generated machine selects the modelled transition and invokes the action. `connSend()`
  queues the data and asks the machine: in FinWait1 the machine does not take `evSend`, and
  `connSend()` returns false - RFC 9293's "connection closing" - without an
  `if (state == ...)` of its own.
- **It does not read the machine's state variables.** Where section 3.10.7 checks a segment
  differently in LISTEN, SYN-SENT and the other states, `connection.c` asks the generated
  helpers: `tcpIsInListen()`, `tcpIsInSynSent()`, ... For what it prints it uses
  `tcpGetInnermostActiveState()`, and `tcpGetNameByState()` from `tcp_dbg.h`.
- **An action never calls the machine.** `deliverData()` only puts the data into a buffer;
  the application reads it after the step. A call of `tcp()` inside an action would enter
  the machine again in the middle of a transition.

## Run it

`generated/` holds the generated code, so building and running need only `make` and a C
compiler. On macOS:

```sh
make
sudo ./tcpdemo server    # then in a second terminal:   nc 10.200.0.2 7000
sudo ./tcpdemo client    # first in a second terminal:  nc -l 7001
make selftest
sudo ./selftest          # both directions against the Mac's TCP, then with lost segments, checked
```

Root is needed to create the interface, a utun device; it goes away when the program ends.
Ctrl-C aborts a connection: the other end gets a RST. [What it prints](#what-it-prints)
explains the output.

On Linux it is the same, with a tun device. With Docker, `make docker-test` builds and runs
the self-test in a Linux container, without sudo on the Mac.

Without network and without root:

```sh
make route-test      # the test routes of the model check, replayed on the generated machine
make protocol-test   # packets, windows, the TCB and the adapter
make sanitize-test   # both again, built with AddressSanitizer and UndefinedBehaviorSanitizer
```

### After a change to the model

The model is a file of SinelaboreRT's built-in editor; `-E` opens it there:

```sh
export CODEGEN_PATH=/path/to/sinelaboreRT/bin    # the folder of codegen.jar
(cd model && java -cp "$CODEGEN_PATH/*" codegen.Main -p ssc -E -l cx -o ../generated/tcp tcp.xml)
```

Then generate, check and test again. `make check` needs the Z3 jar of your platform beside
`codegen.jar` for the values of the guards (see [Appendix B](#appendix-b-tests-and-checks)):

```sh
make generate     # generated/ anew from model/: the code and the drawing
make check        # model check and reachability search (codegen -c2): routes and values
make route-test   # the new routes
make protocol-test
make
```

### If it does not run

- `cannot create a utun interface: Operation not permitted`: run it with `sudo`.
- 10.200.0.1 and 10.200.0.2 are taken on your network: change `HOST_IP` and `OUR_IP` in
  `src/tun.h`.
- The client and the self-test accept a connection on the Mac's side; if the macOS firewall
  asks, allow it.

## What it prints

Two TCPs talk to each other over the virtual interface:

- **the host**: the operating system's own TCP, at 10.200.0.1. In the self-test a thread of
  `selftest` uses it through ordinary sockets; in `server` and `client` mode it is `nc`.
- **the state machine**: the TCP of this example, generated from the model, at 10.200.0.2.

`tcpdemo` prints every segment that crosses the interface, and every step of the state
machine. A *segment* is one message of TCP - a header, perhaps with data - the way a
telegram is one message of a fieldbus. Each segment travels inside one IP packet.

It prints them **as the state machine sees them**: the state machine is always on the left,
the host on the right, and the arrow points the way the segment travels.

```
    the state machine                                  the host
    10.200.0.2                                         10.200.0.1

    ->   the state machine sends      ---------->      the host receives
    <-   the state machine receives   <----------      the host sends
```

So `-> SYN` means "the state machine sends a SYN to the host", and `<- SYN,ACK` means "the
host sends a SYN,ACK, and the state machine receives it". The `-->` inside a step,
`SynSent --evRcvSynAck--> Established`, is something else: it leads from one state to the
next and sends nothing.

Each line starts with what kind of line it is:

| Line starts with | Meaning |
| --- | --- |
| `->` | a segment the state machine **sends** to the host |
| `<-` | a segment the state machine **receives** from the host |
| three spaces | a **step of the state machine**: `From --event--> To` for a transition, `State: event` if the state stays the same (an inner transition, or a retransmission back into the state), `State: event - ignored` if the state has no transition for the event |
| three spaces and `(...)` | a **remark** on the segment above: why it caused no event, why it was answered with a RST, that it was lost, or that it was sent again |
| `app:` | what the **application** in `app.c` does or receives |
| `client:`, `server:` | what the application is about to do |

A segment line reads like this:

```
-> PSH,ACK  seq 1    ack 1     29 bytes "hello from the state machine\n"
   flags    seq      ack       the data, if any
```

- **flags**: SYN, ACK, FIN, RST, PSH, as explained in
  [Appendix A](#appendix-a-the-tcp-you-need).
- **seq**: the number of the segment's first byte. Each side starts its numbers at an
  initial sequence number of its own; this example draws that number from the host's
  random source. To keep the print readable, numbers are shown counting from that start,
  so each side's SYN is `seq 0`. tcpdump shows them the same way.
- **ack**: present when the ACK flag is set: "I have everything before this number".
  Every segment after the first of a handshake carries ACK.
- **addresses**, `10.200.0.2:50419 > 10.200.0.1:7001`: sender `>` receiver, IP and port.
  They say the same as the arrow: on a `->` line the state machine's address comes first, on
  a `<-` line the host's. Printed only on SYN and RST segments, where a connection begins or
  ends, and on segments for no connection; all the others belong to the same connection.

A step is printed *before* the segments it sends, so a step and the lines below it read like
a label of Figure 5: "rcv SYN / snd SYN,ACK".

Here is the run from the top of this page in full. The state machine connects to the host,
sends a line and closes first (the second half of `selftest`; the host answers in capitals):

```
client: connecting to 10.200.0.1:7001
   Closed --evActiveOpen--> SynSent
-> SYN      seq 0               10.200.0.2:50419 > 10.200.0.1:7001
<- SYN,ACK  seq 0    ack 1      10.200.0.1:7001 > 10.200.0.2:50419
   SynSent --evRcvSynAck--> Established
-> ACK      seq 1    ack 1
   Established: evRcvAck
app: sends a line and closes its side
   Established: evSend
-> PSH,ACK  seq 1    ack 1     29 bytes "hello from the state machine\n"
   Established --evClose--> FinWait1
-> FIN,ACK  seq 30   ack 1
<- ACK      seq 1    ack 30
   FinWait1: evRcvAck
<- PSH,ACK  seq 1    ack 31    29 bytes "HELLO FROM THE STATE MACHINE\n"
   FinWait1 --evRcvAckOfFin--> FinWait2
   FinWait2: evRcvAck
   FinWait2: evRcvData
-> ACK      seq 31   ack 30
app: received 29 bytes: HELLO FROM THE STATE MACHINE
<- FIN,ACK  seq 30   ack 31
   FinWait2 --evRcvFin--> TimeWait
-> ACK      seq 31   ack 31
   TimeWait --timeout--> Closed
```

Read from the top:

1. **The handshake.** The application opens actively: the machine goes to SynSent and sends
   a SYN. The host answers SYN,ACK; `ack 1` acknowledges our SYN, which counts as byte 0.
   The machine goes to Established and sends the ACK of the host's SYN: the three segments
   of the handshake. The ACK of our SYN also stops the retransmission timer, because
   nothing of ours is outstanding.
2. **Data and our FIN.** The application sends 29 bytes, numbered 1 to 29 (an inner
   transition: the machine stays in Established), and closes at once: FinWait1, and our FIN
   goes out as number 30.
3. **The host acknowledges in two steps.** Its first ACK says `ack 30`: it has the 29 bytes,
   not yet the FIN. That ACK moves SND.UNA, so `connection.c` gives the machine `evRcvAck`,
   and the retransmission timer starts again for the FIN that is still outstanding. The next
   segment says `ack 31`: the FIN is acknowledged too (FinWait1 → FinWait2), and the same
   segment brings the host's answer, 29 bytes (`FinWait2: evRcvData`). The machine
   acknowledges them: `ack 30`.
4. **The host closes.** Its FIN (number 30 on its side) takes the machine to TimeWait; our
   ACK of it, `ack 31`, is the last segment. After 2 MSL - 4 s in the demo - the timeout
   takes the machine to Closed.

The answer arrives after the state machine has closed its side: TCP closes each direction on
its own, and FinWait2 still receives.

The rest of `selftest` runs the same two connections again, each time with one segment
of the state machine lost on the way. Here the FIN is lost:

```
-> FIN,ACK  seq 30   ack 1
   (lost on the way: the self-test dropped it)
<- ACK      seq 1    ack 30
   FinWait1: evRcvAck
   FinWait1: timeout
-> FIN,ACK  seq 30   ack 1
   (retransmission 1 of this segment; the next timeout after 2 s)
<- PSH,ACK  seq 1    ack 31    29 bytes "HELLO FROM THE STATE MACHINE\n"
   FinWait1 --evRcvAckOfFin--> FinWait2
```

The host has the data, not the FIN: `ack 30`. No ACK of the FIN comes, the retransmission
timeout of FinWait1 expires - 1 s, 17 ms on the demo's clock - and the machine sends the FIN
again, from the same state, with a timeout twice as long for the next try. This time the
host acknowledges it. When data is lost, the data goes again; if it was the last data
before the FIN, the FIN goes with it in the same segment.

## The state machine

The model follows Figure 5 of RFC 9293 arrow by arrow. Added to the figure:

- the inner transitions for data, which the figure does not show: SEND sends in Established
  and CloseWait only and queues the data in SynSent and SynRcvd; data is taken in
  Established, FinWait1 and FinWait2 only (RFC 9293 sections 3.10.2 and 3.10.7.4);
- the superstates Open and Connected, for ABORT and for a RST from the other end, which the
  figure does not show either (its note 3);
- the entry actions: Closed's `deleteTcb()` is the RFC's "delete TCB" on every way into
  Closed; Established's `sndData()` sends what a SEND queued before the connection stood;
- retransmission and a fixed retry limit (RFC 9293 section 3.10.8).

### States

#### No connection

| State | Meaning |
| --- | --- |
| Closed | There is no connection and no TCB. Every way into Closed deletes the TCB (the entry action `deleteTcb()`). |

Every other state is inside the superstate **Open**: there is a TCB. A passive OPEN enters
Open at its default state, Listen; an active OPEN goes straight to SynSent. Five of these
states - SynRcvd, Established, FinWait1, FinWait2 and CloseWait - are also inside the
superstate **Connected**; [Superstates](#superstates-abort-and-rst-written-once) explains why.

#### Opening

| State | Meaning | Waits for |
| --- | --- | --- |
| Listen | The application opened *passively*, as a server: it waits for anyone to connect. | A SYN from a client. Or a SEND, if the OPEN named a remote end: then it connects itself, as SynSent. A RST is ignored: there is no connection it could reset. A CLOSE ends it. |
| SynSent | The application opened *actively*, as a client: our SYN is out. | The SYN,ACK of the server. A RST means "refused". A SYN alone means both ends connect to each other at the same time; then it goes on as SynRcvd. A CLOSE gives up. |
| SynRcvd | A SYN came in and we answered with SYN,ACK. | The ACK of our SYN, the third segment of the handshake. A RST sends it back to Listen if it came from there (passive OPEN), and to Closed after an active OPEN, when both ends connected at the same time (the figure's note 1). |

#### Established

From Established on, both sides know each other's sequence numbers: RFC 9293 section 3.5
calls these states *synchronized*.

| State | Meaning | Waits for |
| --- | --- | --- |
| Established | The connection is up; data flows both ways. | A CLOSE of our application (we send a FIN once the data queued before it has gone out), or the FIN of the other end. |

#### Closing: we close first

| State | Meaning | Waits for |
| --- | --- | --- |
| FinWait1 | Our application closed; our FIN is out. Data from the other end still arrives. | The ACK of our FIN (on to FinWait2), or the other end's FIN (both closed at once: Closing). |
| FinWait2 | Our FIN is acknowledged; our direction is closed. Data from the other end still arrives. | The FIN of the other end. |
| TimeWait | Both directions are closed and acknowledged; the last segment was our ACK of their FIN. | 2 MSL (240 s; 4 s in this demo). If our last ACK got lost, the other end sends its FIN again; we answer it, and the 2 MSL start again. And late segments of this connection die out before the same ports can be used again. |

#### Closing: the other end closes first

| State | Meaning | Waits for |
| --- | --- | --- |
| CloseWait | The other end sent its FIN: it sends no more. We may still send. | A CLOSE of our application; then we send our FIN, after the data queued before it. |
| LastAck | Our FIN is out too. | The ACK of our FIN; then the connection is gone (Closed). |

#### Closing: both at once

| State | Meaning | Waits for |
| --- | --- | --- |
| Closing | Both FINs crossed on the way: we sent ours, then got theirs before the ACK of ours. | The ACK of our FIN; then TimeWait. |

The two normal ways through, which `selftest` checks:

- **Server**, the other end closes first: Closed → Listen → SynRcvd → Established → CloseWait → LastAck → Closed
- **Client**, we close first: Closed → SynSent → Established → FinWait1 → FinWait2 → TimeWait → Closed

### Events

`src/connection.c` turns the three kinds of events of section 3.10 into events of the
machine.

#### Calls from the application

The application uses TCP with a handful of calls, the ones a socket API offers too:

| Event | Call | Meaning |
| --- | --- | --- |
| evPassiveOpen | OPEN, passive (`connOpenPassive()`) | Wait for connections, as a server. Carries our address and port (`localIp`, `localPort`). |
| evActiveOpen | OPEN, active (`connOpenActive()`) | Connect to a remote end, as a client. Carries both ends (`localIp`, `localPort`, `remoteIp`, `remotePort`). |
| evSend | SEND (`connSend()`) | The application has put data into the send buffer. |
| evClose | CLOSE (`connClose()`) | The application will send nothing more. It can still receive. |
| evAbort | ABORT (`connAbort()`, Ctrl-C in the demo) | Drop the connection at once. |

`connSend()` and `connClose()` return false when the machine does not take the event: a SEND
after our CLOSE, for example.

#### Arriving segments

`connection.c` checks a segment's numbers: is it for this connection, and is it the one
expected next? Then it says what the segment carries:

| Event | The segment carries | Meaning |
| --- | --- | --- |
| evRcvSyn | SYN, without ACK | Someone wants to connect. In SynSent: both ends connect at the same time. |
| evRcvSynAck | SYN,ACK, acknowledging our SYN | The server accepts our connection. |
| evRcvAckOfSyn | ACK of our SYN | The handshake is complete. |
| evRcvAckOfFin | ACK of our FIN | Our direction is closed for good. |
| evRcvAck | a new cumulative ACK | Restarts the RTO if data remains outstanding, stops it if not. |
| evSendReady | newly usable send-window space | Queued data may go out. |
| evRcvData | data, exactly the bytes expected next | Data for the application. |
| evRcvFin | FIN | The other end sends no more. In TimeWait: its FIN again, because our ACK of it was lost. |
| evRcvRst | RST | The other end refuses or aborts the connection. |

An ACK that moves SND.UNA takes the acknowledged data off the retransmission queue
(`tcbAcknowledged()` in `tcb.c`) and gives the machine `evRcvAck`; a newly usable send
window gives `evSendReady`.

**One segment, several events.** A segment can bring an ACK, data and a FIN at once.
`connection.c` hands them to the machine in the order of RFC 9293 section 3.10.7.4: the ACK
(fifth step), the data (seventh), the FIN (eighth). In the run above, one segment
acknowledges our FIN and brings the host's answer: `evRcvAckOfFin` and `evRcvAck`, then
`evRcvData`. That order is also why there is no arrow
from FinWait1 to TimeWait: a segment that acknowledges our FIN and brings the other FIN (the
figure's note 2) takes the machine through FinWait2.

#### Timeouts

| Event | Meaning |
| --- | --- |
| `after(240s)` | In TimeWait: 2 MSL has passed. The demo's clock runs 60 times fast, so it takes 4 s. |
| `rtoTimer: after(TCB->rto ms)` | In the states that wait for an ACK: the named retransmission timer has expired. The duration is read from the TCB when the state is entered. See [Timers](#timers). |

#### Events with parameters

OPEN has parameters - the addresses and ports - and the two OPEN events carry them. The
model declares them (`<ssc:EventPayloads>` in `tcp.xml`), and the generator makes a message
type of them: `TCP_MSG_T` in `generated/tcp_ext.h`, the event plus, for these two events,
their fields. In the branch of an OPEN event the generated code reads the fields into
constants of the same names, so the transition's action can simply say
`createTcb(TCB, localIp, localPort, remoteIp, remotePort)`. `connOpenActive()` only fills in
the message and sends it. Every other event carries nothing.

### Guards

The guards come from the RFC's text:

- `evSend [REMOTE_KNOWN]` in Listen: a SEND turns the passive OPEN into an active one, but
  only if the OPEN named the remote end; otherwise there is nobody to send to (RFC 9293
  section 3.10.2). `createTcb()` put the OPEN's remote end into the TCB on the way into
  Listen. This example's passive OPEN never names it, so a SEND there is refused.
- `evRcvRst [!ACTIVE_OPEN]` in SynRcvd: after a passive OPEN, a RST returns to Listen; after
  an active one it ends in Closed (the figure's note 1). `sndSyn()` marks the TCB; a passive
  OPEN never sends a SYN of its own. After an active OPEN the guard is false, SynRcvd does
  not take the RST, and Open's transition ends the connection: an inner state that does not
  take an event leaves it to its superstate.
- `evClose [NOTHING_QUEUED]` in SynRcvd: a CLOSE sends the FIN at once, but only if no data
  is queued, because the FIN must come after the data. With data queued, the RFC
  remembers the CLOSE until the connection is established; this example refuses it instead,
  and `connClose()` returns false. (A SEND in SynSent or SynRcvd only queues the data;
  Established's entry action `sndData()` sends it as soon as the connection is up.)
- `evClose [UNSENT]` in Established and CloseWait: data is queued that the peer's window has
  not let out yet. The CLOSE waits (`deferClose()`). Once an ACK has let the rest of the
  data go out, `connection.c` gives the machine `evClose` again; now `[!UNSENT]` holds, and
  the FIN follows the data (RFC 9293 section 3.10.4).
- `[UNACKED]` on SEND and the guards on the choices after `rtoTimer`: see [Timers](#timers).

The guards are written with defines of the model, and each define calls a query: an
operation of the model (`<ssc:Operations>` in `tcp.xml`) that returns `bool`.

| Define | Calls | True when |
| --- | --- | --- |
| `UNACKED` | `unacked(instanceVar)` | data of ours is not acknowledged yet: SND.UNA is behind SND.NXT |
| `UNSENT` | `unsent(instanceVar)` | data is queued that has not been sent |
| `RETRIES_LEFT` | `retriesLeft(instanceVar)` | tries are left: fewer than `MAX_RETRIES` retransmissions |
| `REMOTE_KNOWN` | `remoteKnown(instanceVar)` | the OPEN named the remote end |
| `ACTIVE_OPEN` | `activeOpen(instanceVar)` | our SYN went out first |
| `NOTHING_QUEUED` | `nothingQueued(instanceVar)` | no data is queued |

The defines keep the diagram readable. They are private defines of the class
(`<ssc:Defines>`), so the generator writes them into `tcp.c`, where `instanceVar` is the
machine's instance; the guard check reads them expanded, as the compiler does. The
generated `tcp.h` declares the queries, and `src/queries.c` answers them from the TCB:
`unacked()` says whether `sndUna` and `sndNxt` differ. Because the model declares what the
queries return, the generator's Z3 solver can reason about the guards: it checks that the
guards of one event do not overlap, and it gives every test route the values that take its
guards ([Appendix B](#appendix-b-tests-and-checks)).

### Superstates: ABORT and RST written once

RFC 9293 section 3.10.5 says per state what ABORT does. It always ends in Closed; a RST tells
the other end, where that end still has reason to send or wait:

| State | RST? | Why |
| --- | --- | --- |
| Closed | - | There is nothing to abort; the machine does not take the event. |
| Listen, SynSent | no | There is no other end yet, or it has not answered. |
| SynRcvd, Established, FinWait1, FinWait2, CloseWait | yes | The other end may still send, or wait for our data. |
| Closing, LastAck, TimeWait | no | Both FINs are out; neither side sends data any more. |

The model writes the common case once: `evAbort` on Open goes to Closed without a RST. The
five states that send a RST are in the superstate Connected, which has
`evAbort / sndRst(TCB)`. A transition of an inner state goes before one of its superstates,
so in those five states Connected's is taken and Open's never is. Nothing enters Connected
as a whole; it has a default state, SynRcvd, only because the generator asks every
composite state for one.

A RST from the other end works the same way: `evRcvRst` on Open ends the connection in every
state with a TCB (RFC 9293 sections 3.10.5 and 3.10.7). Two states answer it themselves:
Listen ignores it, and SynRcvd returns to Listen after a passive OPEN (see
[Guards](#guards)). The code generator points out each of these overrides, so that none is
an accident; [Appendix B](#appendix-b-tests-and-checks) lists its messages.

### Timers

**TIME-WAIT.** `after(240s)` in TimeWait is 2 MSL, with the MSL of two minutes that
RFC 9293 takes. If the other end's FIN comes again because our ACK of it was lost, the
machine acknowledges it and enters TimeWait anew, so the 2 MSL start again (section
3.10.7.4).

**Retransmission.** One named timer, `rtoTimer`, belongs to the machine. Each state that
waits for an ACK starts it on entry with `rtoTimer: after(TCB->rto ms)`. When it expires, a
choice decides:

```
SynSent --rtoTimer: after(TCB->rto ms)--> RetrySynSent
RetrySynSent [RETRIES_LEFT] / retransmit(TCB)--> SynSent
RetrySynSent [else] / retransmissionLimit(TCB)--> Closed
```

| State | What goes again |
| --- | --- |
| SynSent | our SYN |
| SynRcvd | our SYN,ACK |
| Established, CloseWait | the first data segment not acknowledged, while there is one |
| FinWait1, Closing, LastAck | the first data segment not acknowledged, else our FIN; with the last data, the FIN goes in the same segment |
| Closed, Listen, FinWait2, TimeWait | nothing: no segment of ours waits for an ACK |

- Entering the waiting state again starts the timer with the RTO that `retransmit()` has
  just doubled: 1, 2, 4, ... s, at most 60 s (RFC 6298 rule 5.5).
- After seven retransmissions the next expiry ends the connection, 183 s after the first
  try: `retransmissionLimit()`, then Closed, whose entry action deletes the TCB. This fixed
  retry limit stands in for the configurable R2 of a full TCP.
- In Established and CloseWait the choice also asks `UNACKED`. With nothing outstanding the
  timeout returns to the same state and does not retransmit. SEND comes in two kinds there:
  with nothing outstanding (`[!UNACKED]`) it enters the state anew, and the timer starts;
  with data outstanding (`[UNACKED]`) it is an inner transition, and the timer that already
  runs for the older data runs on (RFC 6298 rule 5.1). `evSendReady` does the same when the
  peer opens its window.
- A new cumulative ACK is `evRcvAck`, which Open takes in every state: if data remains,
  `rtoTimer: set(TCB->rto ms)` restarts the timer (rule 5.3); if not, `rtoTimer: stop`
  stops it (rule 5.2). The retry count returns to 0. Without a round-trip measurement, a
  backed-off RTO is kept.

`retransmit()` and `retransmissionLimit()` in `tcb.c` do what is not the machine's business:
which segment to send again, and what the RTO is. Measuring it from the round-trip time
instead would change `tcb.c` only.

**How the timers run.** The generated code starts a timer when its state is entered and keeps
a named timer's remaining time when the state is left. `connPoll()` polls the timer service
and hands an expired timer to the machine, which takes it in a step without event. The
demo's clock runs 60 times fast (`CLOCK_SPEEDUP` in `connection.c`): TIME-WAIT lasts 4 s, and
the first retransmission timeout 17 ms.

### The TCB lives in the machine

RFC 9293 keeps one TCB per connection, and the connection's state is part of it. So here the
TCB is part of the machine's instance data: the model declares it as an attribute
(`<ssc:Attributes>` in `tcp.xml`: `TCB_T tcb`), and the generator adds it to
`TCP_INSTANCEDATA_T`. The generated `tcp.h` therefore includes `tcb.h`
(`AdditionalMachineInclude` in `codegen.cfg`). Inside the generated `tcp()` the instance is
`instanceVar`, so this machine's TCB is `&instanceVar->tcb`. The model's header names it
once, as a macro - `#define TCB (&instanceVar->tcb)` - and the actions and timers use the
short name: `sndSyn(TCB)`, `after(TCB->rto ms)`. The queries of the guards get the instance
and read `instanceVar->tcb`. `connection.c` reaches the same TCB as `machine.tcb`. There is
no global TCB: one machine instance is one connection, state and TCB together.

What an event brings travels in the message. Everything else about the connection is in the
machine's instance: the state, written by the generated code, and the TCB, written by the
actions in `tcb.c` and by `connection.c` as it takes a segment apart, and read by the queries
in `queries.c`.

## Ideas to try

- Break it on purpose, and see which test notices, as the table in
  [Appendix B](#appendix-b-tests-and-checks) predicts:
  - In `src/queries.c`, turn `unacked()` round: `==` for `!=`. `make route-test` still
    passes, since stubs stand in for the queries, and so does `make protocol-test`. The
    self-test fails where its FIN is lost: the ACK of its data makes the machine think
    nothing is outstanding, so it stops the retransmission timer, and the host waits in
    vain for the FIN.
  - In `generated/tcp.c`, under `case Established:`, put a `!` before `RETRIES_LEFT`: code
    that no longer does what the model says. The protocol test and the self-test still pass,
    since none of their cases waits out a timeout in Established. `make route-test` fails on
    two of the routes that do: with data outstanding, the connection now gives up while
    tries are left, and retransmits when none are.
  - `git checkout src/queries.c generated/tcp.c` undoes both.
- Lose a segment of the host's: drop one in `tunRead()`, and watch the host's TCP send it
  again and the state machine acknowledge it.
- Measure the round-trip time and compute the RTO from it (RFC 6298 section 2), in
  `tcb.c`. The model stays as it is.
- Let the passive OPEN name the remote end, and use SEND in Listen.
- Give a guard a query of its own: declare it as an operation of the model, answer it in
  `queries.c`, add a stub to `test_routes/route_test.c`, and let `make check` find the values
  that take it.

## Appendix A: The TCP you need

**Segments.** TCP sends its data in *segments*: a header plus, perhaps, a piece of data. The
header holds the two ports, a sequence number, an acknowledgment number, the window (how much
more the sender can take in) and a few flags.

**Sequence numbers.** TCP numbers every byte it sends. Each side starts at an *initial
sequence number* (ISN) of its own. This example draws that number from the host's random
source; a production TCP uses the clock-driven construction of RFC 9293. A segment's
sequence number is the number of its first byte. The acknowledgment number says "I have
everything before this number; send this one next". SYN and FIN count as one number each,
as if they were a byte, so that they can be acknowledged like data.

**The flags.** Each is one bit in the header:

| Flag | Stands for | Means |
| --- | --- | --- |
| SYN | synchronize | "Here is my initial sequence number." Only in the first segment of each side. |
| ACK | acknowledgment | The acknowledgment number is valid. Every segment after the very first carries it. |
| FIN | finish | "I will send no more data." The other direction stays open. |
| RST | reset | "Drop this connection": an abort, or "no such connection here". |
| PSH | push | "Deliver this to the application now." This example sets PSH on the data segments it sends. A received segment is taken whether or not PSH is set. |

A segment can carry several flags at once: SYN,ACK is a SYN that also acknowledges the other
side's SYN. Segments with data carry ACK too.

**Opening: the three-way handshake.** Both sides must learn the other's ISN, and each must
have its own ISN acknowledged. That takes three segments. Here the client starts at x, the
server at y:

```
    client                                       server
    SynSent     -- SYN      seq x            ->  Listen
                <- SYN,ACK  seq y  ack x+1   --  SynRcvd
    Established -- ACK      seq x+1  ack y+1 ->  Established
```

**Closing: each direction on its own.** A FIN closes only the sender's direction; the other
side may go on sending until it sends its own FIN. Here A closes first:

```
    A                                            B
    FinWait1    -- FIN      seq u    ack v   ->  CloseWait    (B may still send)
    FinWait2    <- ACK      seq v    ack u+1 --
                <- FIN      seq v    ack u+1 --  LastAck      (B's application has closed)
    TimeWait    -- ACK      seq u+1  ack v+1 ->  Closed
    ... 2 MSL later: Closed
```

**TCB.** The *transmission control block* holds everything TCP knows about one connection:
the addresses and ports, the sequence numbers, the buffers (`tcb.h`). In this example it is
part of the state machine's instance data; the model calls it `TCB`. It is created by OPEN
and deleted when the connection ends.

**MSL.** The *maximum segment lifetime*, the longest a segment may wander through the network:
two minutes in RFC 9293.

**Retransmission.** A segment can get lost. The sender keeps what it sent until it is
acknowledged, and sends it again if no ACK comes within the *retransmission timeout* (RTO).
If none comes at all, the connection ends after a number of tries. [Timers](#timers) shows how
the model does it.

## Appendix B: Tests and checks

Three tests look at the machine from different sides, and each finds what the others miss:

| Test | Finds | Misses |
| --- | --- | --- |
| Route test | generated code that does not do what the model says: a missing or wrong transition, a guard the wrong way round, a timer that is not started, code and routes from different versions of the model | a model that is wrong for TCP, because the routes come from the model; a mistake in an action or a query, because stubs stand in for them |
| Protocol test | mistakes in the code of packets, the TCB and the adapter: checksums, sequence numbers, windows, the events made of segments | most of the machine: its 38 cases take 12 of the 58 transitions |
| Self-test | whatever makes a connection with a real TCP go wrong, in the model, in an action or in a query | most of the rare paths: it takes 21 of the 58 transitions (on Linux) |

On Linux the protocol test and the self-test together take 24 of the 58 transitions. Only the
routes take the other 34, among them the retry limit in each of seven states, a
retransmission in Established, ABORT, the RST that ends a connection, both ends opening or
closing at once, a CLOSE before the connection is up, and the repeated FIN in TimeWait. So
the routes check every transition but not whether the model is right for TCP, and the tests
written by hand check against TCP but reach fewer than half of the machine: the example needs
both. The route test and the protocol test run in well under a second, without network and
without root; the self-test needs root, or Docker.

| File | Its job |
| --- | --- |
| `test_routes/route_test.c` | The test routes of the model check, replayed on the generated machine, with stubs for the actions and the queries (`make route-test`) |
| `test/protocol_test.c` | Checksums, windows, the TCB and the connection adapter, without root (`make protocol-test`) |
| `test/selftest.c` | The self-test: the application against the host's own TCP, with lost segments (`make selftest`) |
| `test/host.h`, `test/host.c` | The other end in the self-test: ordinary sockets of the host's TCP |
| `test/lossy_link.h`, `test/lossy_link.c` | A link that loses a segment: `tunRead()` and `tunWrite()` in front of the real ones |
| `test/trace_record.h`, `test/trace_record.c` | Records the states entered and the retransmissions: `traceStepEnd()` and `traceNote()` in front of the real ones |

**The routes of the model check** (`make route-test`). `test_routes/route_test.c` reads
`check/tcp_tests.csv` and runs each of the 48 routes on a new machine. Each row of the file is
one step: the state it leaves, the state it enters, its trigger - an event or time - and,
where a guard decides the step, values under which the generated code takes it:

```
Route,From,To,Trigger,ConstraintsFrom,ConstraintsTo,Values
22,Established,Established,evSend (Established: evSend[UNACKED] with unacked(instanceVar) = true),,,Established: unacked(instanceVar) = true
```

The generator's Z3 solver found these values. For the `[else]` after a timeout in
Established it gives `retriesLeft(instanceVar) = false, unacked(instanceVar) = true`: no tries
left, with data outstanding. The program has stubs in place of the actions, which do
nothing, and in place of the six queries, which return the values of the current step. For
each step it finds the event by the name the generator wrote into `tcp_dbg.h`, sets the
queries, sends the event or lets the simulated clock run that long, and checks that the
machine took exactly one step and is in the state the route names. It knows nothing of what
the guards mean, only the names of the queries. If the code asks a query for which the step
names no value, the step fails; a query the model adds stops the link until it has a stub.

The routes name states, not actions, so two transitions into the same state look alike to
them: in Established, the inner `evSend [UNACKED]` and the self-transition `evSend [!UNACKED]`.
The real actions and queries run in the protocol test and the self-test.

**Packets and the adapter** (`make protocol-test`). The real `segment.c`, `tcb.c`,
`queries.c` and `connection.c` run against a fake link: bad checksums, fragments, an
unacceptable ACK in SYN-RECEIVED, the peer window, a deferred FIN, a fresh passive ISS, and a
536-byte payload with a FIN. `make sanitize-test` builds and runs the route test and the
protocol test again with AddressSanitizer and UndefinedBehaviorSanitizer.

**The self-test** (`make selftest`, then `sudo ./selftest`; or `make docker-test`). The
application runs against the host's own TCP in both directions: first as they come, then
each time with one segment of the state machine lost on the way - its SYN, its SYN,ACK, its
data, its FIN, its answer (`linkLoseNextSent()` in `test/lossy_link.c`). It checks the states
entered and the retransmissions. The self-test is built from the same files of `src/` as
`tcpdemo`, `main.c` aside. The Makefile builds `tun_*.c` and `trace.c` for it with
`tunRead()`, `tunWrite()`, `traceStepEnd()` and `traceNote()` renamed to `...Real()`, so that
the calls go to `test/` first.

**The model check** (`make check`, `codegen -c2`). The search finds 11 reachable
configurations and takes all 58 transitions. It writes the 48 test routes that cover them to
`check/tcp_tests.csv` and `check/tcp_tests.xlsx`: one row per step, with the route's number,
the state it leaves, the state it enters, the trigger and the values for its guards. The CSV
is kept in git, so `make route-test` needs no code generator; `make check` writes it anew. A
duration written as an expression, `after(TCB->rto ms)`, is taken as 1 s; the search states
that assumption. Guards are decided with the Z3 solver when `CheckGuardsWithSolver=yes` (set
in `model/codegen.cfg`) and the Z3 jar of your platform lies beside `codegen.jar`. Without the
jar the generator says so (M1081), skips the guard check, and writes the routes without
values, which `make route-test` refuses. Each value holds for its own step: the search does
not follow what the actions write, which is why the route test sets the queries anew before
every step.

The generator notes M1027 seven times: for Connected and each state in it, whose ABORT goes
before Open's, and for Listen, whose RST goes before Open's. With Z3 it also reports M1083
three times: Connected's ABORT, Listen's RST, and SynRcvd's RST after a passive OPEN each
override Open's transition. All of them are intended.

## Appendix C: What a real TCP does as well

This example checks the checksums of incoming segments and drops IPv4 fragments. A full TCP
also does the following, which this example leaves out:

- **Many connections**, IPv6, and IP and TCP options. This example keeps one IPv4
  connection, without options.
- **Round-trip time.** The RTO starts at 1 s and doubles (RFC 6298 rules 2.1, 5.5 and 5.7).
  It is not measured from the round trip.
- **Retransmission.** Only the first unacknowledged segment is sent again. There is no R1
  notification to the application, and no separate USER TIMEOUT that the application can
  set. The retry limit of this example is fixed.
- **Out-of-order data.** Only the bytes expected next are kept. A segment that arrives
  early is acknowledged and dropped. Its ACK is still taken, so a lost FIN cannot hide
  later acknowledgments.
- **Flow control.** The peer's window is used, without window scaling and without
  zero-window probes.
- **Congestion control** (RFC 5681).
- **Data on a SYN.** A SYN carries no payload here. Both ends send at most 536 bytes per
  segment.
- **RFC 5961.** The checks of a RST and of a SYN in a synchronized state are simpler.
- **User notifications.** The application sees OPEN, SEND, RECEIVE, CLOSE and ABORT. It
  does not receive the full set of RFC notifications.
- **Three cases of RFC 9293 section 3.10:** an active OPEN in Listen; a CLOSE in SynRcvd
  while data is queued, which this example refuses; and a SYN in SynRcvd after a passive
  OPEN, which the RFC answers by returning to Listen.
