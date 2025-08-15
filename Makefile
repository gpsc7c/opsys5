CC = g++ -g3 -ggdb
CFLAGS = -g3 -Wall -Wshadow
TARGET1 = user_proc
TARGET2 = oss

OBJS1 = user_proc.o
OBJS2 = oss.o

all:	$(TARGET1) $(TARGET2)

$TARGET1:	$(OBJS1)
	$(CC) -o $(TARGET1) $(OBJS1)

$TARGET2:	$(OBJS2)
	$(CC) -o $(TARGET2) $(OBJS2)

user_proc.o:	user_proc.cpp
	$(CC) $(CFLAGS) -c user_proc.cpp
oss.o:	oss.cpp increment.h
	$(CC) $(CFLAGS) -c oss.cpp increment.h PCB.h textOut.h

clean:
	/bin/rm -f *.o *.gch $(TARGET1) $(TARGET2) logfile.txt msgq.txt
cleanprgm:
	/bin/rm -f *.o *.gch $(TARGET1) $(TARGET2)
cleantxt:
	/bin/rm -f logfile.txt msgq.txt
