# Makefile
all: myproject

myproject: main.c mythread.c
	gcc -o myproject main.c mythread.c -w

clean:
	rm -f myproject