CC ?= cc
AR ?= ar
CFLAGS ?= -O2 -Wall -Wextra
.PHONY: all test clean
all: build/libdavinci-fp-hw.a
build/fp_hw.o: hardware/fp_hw.c hardware/fp_hw.h
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=gnu11 -c $< -o $@
build/libdavinci-fp-hw.a: build/fp_hw.o
	$(AR) rcs $@ $<
test: all
	sh tests/check.sh
clean:
	rm -f build/fp_hw.o build/libdavinci-fp-hw.a
