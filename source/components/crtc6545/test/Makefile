# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      Makefile
#       Purpose :   Tests the picture's shape, its light pen and sharing its memory.
#       Date :      28th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************

test: build/crtc6545test
	build/crtc6545test

build/crtc6545test: crtc6545test.c $(wildcard ../src/*.[ch] ../include/*.h)
	mkdir -p build
	$(CC) -O2 -Wall -Werror -DRUNTIME -I../include -I../src -I../../../shared/systems/common/include -o $@ crtc6545test.c ../src/crtc6545.c

clean:
	rm -rf build

.PHONY: test clean
