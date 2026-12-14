# SOLVE shares its engine with GRAPH but is a standalone calculator program.
.PHONY: all clean
all:
	$(MAKE) -C ../graph APP=SOLVE
	mkdir -p bin
	cp ../graph/bin/SOLVE.8xp bin/SOLVE.8xp

clean:
	$(MAKE) -C ../graph APP=SOLVE clean
	rm -f bin/SOLVE.8xp
