# Prints the model check and the reachability search (-c2).
# CODEGEN_PATH is the folder of codegen.jar (and of the Z3 jar, if you use the guard check).
ifndef CODEGEN_PATH
$(error CODEGEN_PATH is not set)
endif

JAVA ?= java
JFLAGS = -Djava.security.manager=allow -cp "$(CODEGEN_PATH)/*" codegen.Main

.PHONY: all c2 c svg clean

all: c2

c2:
	$(JAVA) $(JFLAGS) -p ssc -l cx -c2 -o blinker blinker.xml

c:
	$(JAVA) $(JFLAGS) -p ssc -l cx -c -o blinker blinker.xml

svg:
	$(JAVA) $(JFLAGS) -p ssc -l svg -o blinker blinker.xml

clean:
	rm -f blinker.c blinker.h blinker_*.h blinker_tests.csv blinker_tests.xlsx blinker.svg
