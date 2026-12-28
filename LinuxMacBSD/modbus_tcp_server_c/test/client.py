#!/usr/bin/env python3
"""A small Modbus TCP client, Python's standard library only.

    client.py read ADDRESS [QUANTITY]       function 3
    client.py input ADDRESS [QUANTITY]      function 4
    client.py write ADDRESS VALUE           function 6
    client.py write ADDRESS VALUE VALUE...  function 16
    client.py coils ADDRESS [QUANTITY]      function 1
    client.py discrete ADDRESS [QUANTITY]   function 2
    client.py set ADDRESS 0|1               function 5
    client.py set ADDRESS 0|1 0|1...        function 15
    client.py test                          a self-test against a running server; it writes registers
                                            and coils

Option: --port N, default 1502.
"""
import argparse
import socket
import struct
import sys
import time

CLIENT_MAX = 8                  # as in src/main.c
PROBLEMS = {1: "illegal function", 2: "illegal data address", 3: "illegal data value"}


class ModbusError(Exception):
    pass


class Client:
    def __init__(self, port):
        self.socket = socket.create_connection(("127.0.0.1", port), timeout=5)
        self.transaction = 0

    def close(self):
        self.socket.close()

    def receive(self, count):
        data = b""
        while len(data) < count:
            more = self.socket.recv(count - len(data))
            if not more:
                raise ConnectionError("the server closed the connection")
            data += more
        return data

    def telegram(self, pdu):
        self.transaction += 1
        return struct.pack(">HHHB", self.transaction, 0, len(pdu) + 1, 1) + pdu

    def reply(self, transaction, function):
        got, protocol, length, unit = struct.unpack(">HHHB", self.receive(7))
        pdu = self.receive(length - 1)
        if (got, protocol, unit) != (transaction, 0, 1):
            raise ModbusError("the reply does not belong to the request")
        if pdu[0] == function | 0x80:
            raise ModbusError(PROBLEMS.get(pdu[1], "exception %d" % pdu[1]))
        return pdu[1:]

    def request(self, pdu):
        self.socket.sendall(self.telegram(pdu))
        return self.reply(self.transaction, pdu[0])

    def read(self, address, quantity=1, function=3):
        data = self.request(struct.pack(">BHH", function, address, quantity))
        return list(struct.unpack(">%dH" % quantity, data[1:]))

    def read_input(self, address, quantity=1):
        return self.read(address, quantity, 4)

    def write(self, address, values):
        if len(values) == 1:
            self.request(struct.pack(">BHH", 6, address, values[0]))
        else:
            self.request(struct.pack(">BHHB%dH" % len(values), 16, address, len(values), 2 * len(values), *values))

    def read_bits(self, address, quantity=1, function=1):
        data = self.request(struct.pack(">BHH", function, address, quantity))[1:]
        return [data[i // 8] >> (i % 8) & 1 for i in range(quantity)]

    def read_discrete(self, address, quantity=1):
        return self.read_bits(address, quantity, 2)

    def set(self, address, values):
        if len(values) == 1:
            self.request(struct.pack(">BHH", 5, address, 0xFF00 if values[0] else 0))
        else:
            data = bytearray((len(values) + 7) // 8)
            for i, value in enumerate(values):
                data[i // 8] |= bool(value) << (i % 8)
            self.request(struct.pack(">BHHB", 15, address, len(values), len(data)) + data)


def refused(call, *arguments):
    try:
        call(*arguments)
    except ModbusError as problem:
        return str(problem)
    return "not refused"


def self_test(port):
    client = Client(port)
    assert client.read(5, 3) == [1005, 1006, 1007]
    client.write(10, [4711])
    client.write(11, [1, 2, 65535])
    assert client.read(10, 4) == [4711, 1, 2, 65535]
    assert refused(client.read, 99, 2) == "illegal data address"
    assert refused(client.read, 0, 126) == "illegal data value"
    assert refused(client.request, b"\x2b") == "illegal function"
    print("requests: ok")

    replies = client.read_input(1)[0]
    assert client.read_input(1) == [replies + 1]
    uptime = client.read_input(0)[0]
    time.sleep(1.2)
    assert client.read_input(0)[0] in (uptime + 1, uptime + 2)
    assert refused(client.read_input, 2) == "illegal data address"
    print("input registers: ok")

    assert client.read_bits(5, 12) == [0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0]
    ten = [1, 0, 1, 1, 0, 0, 1, 1, 1, 0]
    client.set(19, ten)
    assert client.read_bits(18, 12) == [1] + ten + [0]
    for value in (1, 0):
        client.set(0, [value])
        assert client.read_bits(0) == [value]
        assert client.read_discrete(1) == [value]
    blink = client.read_discrete(0)
    time.sleep(1.0)
    assert client.read_discrete(0) != blink
    assert refused(client.read_bits, 99, 2) == "illegal data address"
    assert refused(client.read_discrete, 2) == "illegal data address"
    print("coils and discrete inputs: ok")

    for byte in client.telegram(struct.pack(">BHH", 3, 5, 1)):
        client.socket.sendall(bytes([byte]))
        time.sleep(0.01)
    assert client.reply(client.transaction, 3) == b"\x02" + struct.pack(">H", 1005)
    first = client.telegram(struct.pack(">BHH", 3, 6, 1))
    client.socket.sendall(first + client.telegram(struct.pack(">BHH", 3, 7, 1)))
    assert client.reply(client.transaction - 1, 3)[1:] == struct.pack(">H", 1006)
    assert client.reply(client.transaction, 3)[1:] == struct.pack(">H", 1007)
    print("a request in pieces, two requests in one: ok")

    client.socket.sendall(b"\x00\x01\x00")
    started = time.monotonic()
    assert client.socket.recv(1) == b""
    assert 1.5 < time.monotonic() - started < 3.5
    client.close()
    print("an incomplete request closes the connection after 2 s: ok")

    client = Client(port)
    assert client.read(5) == [1005]
    client.close()
    print("the next client is served: ok")

    clients = [Client(port) for _ in range(CLIENT_MAX)]
    stuck, others = clients[0], clients[1:]
    stuck.socket.sendall(b"\x00\x01\x00")
    started = time.monotonic()
    for i, client in enumerate(others):
        client.write(20 + i, [100 + i])
    for client in others:
        assert client.read(20, len(others)) == [100 + i for i in range(len(others))]
    assert time.monotonic() - started < 1
    print("%d clients at once, one of them stuck in a request: ok" % CLIENT_MAX)

    late = Client(port)         # connected by the system, not yet accepted by the server
    late.socket.sendall(late.telegram(struct.pack(">BHH", 3, 5, 1)))
    late.socket.settimeout(0.5)
    try:
        late.socket.recv(1)
        raise AssertionError("more than %d clients" % CLIENT_MAX)
    except socket.timeout:
        late.socket.settimeout(5)
    others.pop().close()
    assert late.reply(late.transaction, 3)[1:] == struct.pack(">H", 1005)
    late.close()
    print("one client more waits until another one leaves: ok")

    lazy, other = Client(port), others[0]
    slowest = 0
    try:
        for _ in range(5000):
            lazy.socket.sendall(100 * lazy.telegram(struct.pack(">BHH", 3, 0, 100)))
            started = time.monotonic()
            other.read(5)
            slowest = max(slowest, time.monotonic() - started)
        raise AssertionError("a client that never reads is still connected")
    except (ConnectionError, socket.timeout) as end:
        assert isinstance(end, ConnectionError), "the server does not take requests any more"
    assert slowest < 1 and other.read(5) == [1005]
    for client in [stuck, lazy] + others:
        client.close()
    print("a client that never reads its replies is closed, the others are served: ok")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--port", type=int, default=1502)
    parser.add_argument("command", choices=["read", "input", "write", "coils", "discrete", "set", "test"])
    parser.add_argument("numbers", type=int, nargs="*")
    options = parser.parse_args()
    if options.command == "test":
        self_test(options.port)
        return
    if len(options.numbers) < (2 if options.command in ("write", "set") else 1):
        parser.error("see --help")
    client = Client(options.port)
    address = options.numbers[0]
    if options.command == "write":
        client.write(address, options.numbers[1:])
    elif options.command == "set":
        client.set(address, options.numbers[1:])
    else:
        read, name = {"read": (client.read, "register"), "input": (client.read_input, "input register"),
                      "coils": (client.read_bits, "coil"), "discrete": (client.read_discrete, "discrete input")}[options.command]
        for i, value in enumerate(read(*options.numbers[:2])):
            print("%s %d: %d" % (name, address + i, value))
    client.close()


if __name__ == "__main__":
    try:
        main()
    except (OSError, ModbusError, struct.error) as error:
        sys.exit("error: %s" % error)
