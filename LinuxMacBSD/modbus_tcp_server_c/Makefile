# A Modbus TCP server, generated from model/modbus.xml. See README.md.
#
#   make                build ./modbus_server; generated/ already holds the generated code
#   ./modbus_server     run it on 127.0.0.1:1502; with -t it prints the trace
#   make test           the machine and its activities without a network, then the server
#                       with test/client.py (needs Python 3)
#   make generate       generate generated/ anew from the model (needs CODEGEN_PATH)
#   make check          the model check and the reachability search, codegen -c2; writes the
#                       test routes to check/ (needs CODEGEN_PATH; with the Z3 jar beside
#                       codegen.jar also the values of the guards)
#
# CODEGEN_PATH is the folder of codegen.jar.

CC ?= cc
CFLAGS ?= -std=gnu11 -Wall -Wextra -O1 -g
JAVA ?= java
JFLAGS = -cp "$(CODEGEN_PATH)/*" codegen.Main
TIMER_SERVICE ?= ../../lib/timer_service
TEST_PORT ?= 15020

INCLUDES = -Isrc -Igenerated -I$(TIMER_SERVICE)
MACHINE = generated/modbus.c generated/modbus_trace.c src/adu.c src/registers.c $(TIMER_SERVICE)/timer_service.c
HEADERS = $(wildcard src/*.h generated/*.h) $(TIMER_SERVICE)/timer_service.h
ACTIVITIES = handleRequest readBits readRegisters writeCoil writeCoils writeRegister writeRegisters

modbus_server: src/main.c $(MACHINE) $(HEADERS)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ src/main.c $(MACHINE)

protocol_test: test/protocol_test.c $(MACHINE) $(HEADERS)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ test/protocol_test.c $(MACHINE)

test: protocol_test modbus_server
	./protocol_test
	@./modbus_server $(TEST_PORT) > server.log & server=$$!; sleep 0.5; \
		python3 test/client.py --port $(TEST_PORT) test; result=$$?; kill $$server; exit $$result

sanitize-test:
	rm -f protocol_test modbus_server
	$(MAKE) CFLAGS="$(CFLAGS) -fsanitize=address,undefined" test
	rm -f protocol_test modbus_server

generate: codegen-path
	cd model && $(JAVA) $(JFLAGS) -Trace -p ssc -l cx -o ../generated/modbus modbus.xml
	rm -f generated/modbus_trace.java
	cd model && $(JAVA) $(JFLAGS) -p ssc -l svg -o ../generated/modbus modbus.xml
	cd model && for a in $(ACTIVITIES); do \
		$(JAVA) $(JFLAGS) -p ssc -l svg -t $$a -o ../generated/$$a modbus.xml || exit 1; done

check: codegen-path
	mkdir -p check
	cd model && $(JAVA) $(JFLAGS) -p ssc -l cx -c2 -o ../check/modbus modbus.xml
	rm -f check/modbus.c check/modbus.h check/modbus_ext.h check/modbus_dbg.h

codegen-path:
	@test -n "$(CODEGEN_PATH)" || { echo "CODEGEN_PATH is not set: the folder of codegen.jar"; exit 1; }

clean:
	rm -rf modbus_server protocol_test *.dSYM server.log check/modbus_tests.xlsx

.PHONY: test sanitize-test generate check codegen-path clean
