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
	$(JAVA) $(JFLAGS) -p ssc -l cx -c2 -o two_times two_times.xml

c:
	$(JAVA) $(JFLAGS) -p ssc -l cx -c -o two_times two_times.xml

svg:
	$(JAVA) $(JFLAGS) -p ssc -l svg -o two_times two_times.xml

clean:
	rm -f two_times.c two_times.h two_times_*.h two_times_tests.csv two_times_tests.xlsx two_times.svg
