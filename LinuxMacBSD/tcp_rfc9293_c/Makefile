# The TCP connection state machine of RFC 9293, generated from model/tcp.xml and run
# against the host's own TCP over a virtual network interface. See README.md.
#
#   make                  build ./tcpdemo; generated/ already holds the generated code
#   sudo ./tcpdemo server the state machine as an echo server; also: client
#   make selftest         build ./selftest, then: sudo ./selftest
#   make protocol-test    checksums, windows, the adapter and the TCB, without root
#   make route-test       the test routes in check/, replayed on the generated state machine
#   make generate         generate generated/ anew from the model (needs CODEGEN_PATH)
#   make check            the model check and the reachability search, codegen -c2; writes
#                         the test routes and the values of their guards to check/ (needs
#                         CODEGEN_PATH, and the Z3 jar beside codegen.jar)
#   make docker-test      build and run the self-test in a Linux container, without sudo
#
# CODEGEN_PATH is the folder of codegen.jar.

CC ?= cc
CFLAGS ?= -std=gnu11 -Wall -Wextra -O1 -g
JAVA ?= java
JFLAGS = -cp "$(CODEGEN_PATH)/*" codegen.Main
TIMER_SERVICE ?= lib/timer_service

ifeq ($(shell uname -s),Darwin)
TUN = src/tun_macos.c
else
TUN = src/tun_linux.c
endif

# written by hand
HAND = src/main.c src/app.c src/connection.c src/tcb.c src/queries.c src/trace.c src/segment.c $(TUN)
# written by the code generator, from model/tcp.xml
GENERATED = generated/tcp.c
# the timer service the generated code uses for after(240s)
LIBRARY = $(TIMER_SERVICE)/timer_service.c

tcpdemo: $(HAND) $(GENERATED) $(LIBRARY) $(wildcard src/*.h generated/*.h)
	$(CC) $(CFLAGS) -Isrc -Igenerated -I$(TIMER_SERVICE) -o $@ $(HAND) $(GENERATED) $(LIBRARY) -pthread

# The self-test: the same files but main.c, and test/ in front of two of them. tun_*.c and
# trace.c are built with tunRead/tunWrite and traceStepEnd/traceNote renamed to ...Real, so
# that test/lossy_link.c and test/trace_record.c take those calls and pass them on.
SELFTEST = test/selftest.c test/host.c test/lossy_link.c test/trace_record.c \
           src/app.c src/connection.c src/tcb.c src/queries.c src/segment.c
INCLUDES = -Isrc -Igenerated -I$(TIMER_SERVICE)

selftest: $(SELFTEST) src/trace.c $(TUN) $(GENERATED) $(LIBRARY) $(wildcard src/*.h test/*.h generated/*.h)
	$(CC) $(CFLAGS) $(INCLUDES) -DtunRead=tunReadReal -DtunWrite=tunWriteReal -c -o selftest_tun.o $(TUN)
	$(CC) $(CFLAGS) $(INCLUDES) -DtraceStepEnd=traceStepEndReal -DtraceNote=traceNoteReal -c -o selftest_trace.o src/trace.c
	$(CC) $(CFLAGS) $(INCLUDES) -Itest -o $@ $(SELFTEST) selftest_tun.o selftest_trace.o $(GENERATED) $(LIBRARY) -pthread
	rm -f selftest_tun.o selftest_trace.o

protocol_test: test/protocol_test.c src/connection.c src/tcb.c src/queries.c src/segment.c \
		$(GENERATED) $(LIBRARY) $(wildcard src/*.h generated/*.h)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ test/protocol_test.c src/connection.c src/tcb.c src/queries.c \
		src/segment.c $(GENERATED) $(LIBRARY)

# the test routes that make check writes, replayed on the generated machine, with stubs in
# place of the actions of src/tcb.c and the queries of src/queries.c
route_test: test_routes/route_test.c $(GENERATED) $(LIBRARY) $(wildcard generated/*.h) src/tcb.h
	$(CC) $(CFLAGS) -Isrc -Igenerated -I$(TIMER_SERVICE) -o $@ test_routes/route_test.c \
		$(GENERATED) $(LIBRARY)

protocol-test: protocol_test
	./protocol_test

route-test: route_test
	./route_test check/tcp_tests.csv

sanitize-test:
	rm -f protocol_test route_test
	$(MAKE) CFLAGS="$(CFLAGS) -fsanitize=address,undefined" protocol_test route_test
	./protocol_test
	./route_test check/tcp_tests.csv

generate: codegen-path
	cd model && $(JAVA) $(JFLAGS) -p ssc -l cx -o ../generated/tcp tcp.xml
	cd model && $(JAVA) $(JFLAGS) -p ssc -l svg -o ../generated/tcp tcp.xml

# check/ keeps only the test routes the search writes, not its copy of the code.
# tcp_tests.csv is kept in git, so that make route-test needs no code generator. Without the
# Z3 jar beside codegen.jar it comes without the values of the guards, which make route-test
# needs.
check: codegen-path
	mkdir -p check
	cd model && $(JAVA) $(JFLAGS) -p ssc -l cx -c2 -o ../check/tcp tcp.xml
	rm -f check/tcp.c check/tcp.h check/tcp_ext.h check/tcp_dbg.h

docker-test:
	docker run --rm --cap-add NET_ADMIN --device /dev/net/tun -v "$(CURDIR)":/example:ro gcc:14 \
		sh -c 'cp -r /example /tmp/tcp && cd /tmp/tcp && make clean tcpdemo selftest && ./selftest'

codegen-path:
	@test -n "$(CODEGEN_PATH)" || { echo "CODEGEN_PATH is not set: the folder of codegen.jar"; exit 1; }

clean:
	rm -rf tcpdemo tcpdemo.dSYM selftest selftest.dSYM selftest_*.o \
		protocol_test protocol_test.dSYM route_test route_test.dSYM check/tcp_tests.xlsx

.PHONY: protocol-test route-test sanitize-test generate check docker-test codegen-path clean
