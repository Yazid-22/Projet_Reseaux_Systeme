EXECS = $(patsubst %.c,%,$(wildcard *.c))

all: $(EXECS)

.PHONY = all clean install distclean

%: %.c
	@-echo "=== Creating example program $@"
	@$(CC) $(CFLAGS) -o $@ $< 

install: all
	@-echo "=== Creating bin directory"
	@-/bin/mkdir -p  $(TOPDIR)/bin
	@-echo "=== Copying examples $(EXECS) to bin directory"
	@-/bin/cp $(EXECS) $(TOPDIR)/bin

clean:
	@-\rm -f *.o *~  *.out core* $(EXECS)

distclean: clean
