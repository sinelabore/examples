#!/usr/bin/env python3
"""Pass the board's state reports to SinelaboreRT's viewer (codegen -V).

The target writes one line per change of its state on USART2:
"from=oven;state=Idle". QEMU exposes USART2 as a TCP port
(-serial tcp:...:4446,server=on,wait=off). This reads the lines and sends each
as one UDP datagram to the viewer (127.0.0.1:4445 by default, the UdpPort of
sim.cfg). The last line is sent again every second, so a viewer started after
the board shows the current state too; the viewer ignores a report that did
not change.

The serial side is connected again whenever it closes, e.g. while QEMU starts
or restarts; Ctrl-C ends the bridge.

    state_udp_bridge.py [--tcp 4446] [--host 127.0.0.1] [--udp 4445] [-v]
"""
import argparse
import socket
import time

REPEAT = 1.0


def connect(port):
    """The serial port's TCP connection, retried until QEMU accepts it."""
    while True:
        try:
            return socket.create_connection(("127.0.0.1", port), timeout=2)
        except OSError:
            time.sleep(0.5)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tcp", type=int, default=4446, help="QEMU's TCP port for the target's USART2")
    ap.add_argument("--host", default="127.0.0.1", help="the viewer's address (or a multicast group)")
    ap.add_argument("--udp", type=int, default=4445, help="the viewer's UDP port (UdpPort)")
    ap.add_argument("-v", "--verbose", action="store_true", help="print every report")
    a = ap.parse_args()

    udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    udp.setsockopt(socket.IPPROTO_IP, socket.IP_MULTICAST_TTL, 1)
    target = (a.host, a.udp)
    print(f"bridge: QEMU serial 127.0.0.1:{a.tcp} -> viewer UDP {a.host}:{a.udp}", flush=True)

    last = None
    while True:
        tcp = connect(a.tcp)
        tcp.settimeout(REPEAT)
        buf = b""
        while True:
            try:
                data = tcp.recv(4096)
            except socket.timeout:
                data = None
            except OSError:
                break
            if data == b"":
                break                   # QEMU closed the port; connect again
            if data:
                buf += data
                while b"\n" in buf:
                    line, buf = buf.split(b"\n", 1)
                    line = line.strip()
                    if line:
                        last = line
                        if a.verbose:
                            print("state>", line.decode(errors="replace"), flush=True)
                        udp.sendto(line, target)
            elif last is not None:
                udp.sendto(last, target)    # a viewer started late gets the state
        tcp.close()


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
