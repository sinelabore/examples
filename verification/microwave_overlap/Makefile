# Prints the model check (M1078) and the reachability search (-c2).
# CODEGEN_PATH is the folder of codegen.jar (and of the Z3 jar, if you use the guard check).
ifndef CODEGEN_PATH
$(error CODEGEN_PATH is not set)
endif

JAVA ?= java
JFLAGS = -Djava.security.manager=allow -cp "$(CODEGEN_PATH)/*" codegen.Main

.PHONY: all c2 c svg clean

all: c2

c2:
	$(JAVA) $(JFLAGS) -p ssc -l cx -c2 -o oven oven.xml

c:
	$(JAVA) $(JFLAGS) -p ssc -l cx -c -o oven oven.xml

svg:
	$(JAVA) $(JFLAGS) -p ssc -l svg -o oven oven.xml

clean:
	rm -f oven.c oven.h oven_*.h oven_tests.csv oven_tests.xlsx oven.svg
