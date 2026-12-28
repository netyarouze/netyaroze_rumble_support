CFLAGS  = -O -g
LINKER  = -Xlinker -Map -Xlinker mapfile -Xlinker -Ttext -Xlinker 80090000
RM	= del


PROG = main
OBJS = main.o rumble.o

all: $(PROG)


$(PROG): $(OBJS) 
	$(CC) $(OBJS) $(LINKER) -o $(PROG)
	strip $(PROG)
#	strip $(PROG).exe

main.o:    main.c cntrl.h

rumble.o: rumble.c rumble.h

clean:
	$(RM) $(PROG) 
	$(RM) *.o
