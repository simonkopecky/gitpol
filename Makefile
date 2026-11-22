CC=gcc
CFLAGS=-Wall -pedantic -O3
BIN=gitpol

build:
	${CC} ${CFLAGS} main.c -o ${BIN}

run: build
	./gitpol

all: run
