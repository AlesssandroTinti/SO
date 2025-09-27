main: main.o start.o updates.o functions.o tools.o
	gcc -pthread main.o start.o updates.o functions.o tools.o -lncurses -o main

main.o: main.h main.c
	gcc -c main.c

start.o: main.h start.c
	gcc -c start.c

updates.o: main.h updates.c
	gcc -c updates.c

functions.o: main.h functions.c
	gcc -c functions.c

tools.o: main.h tools.c
	gcc -c tools.c

clean:
	rm -f *.o main null