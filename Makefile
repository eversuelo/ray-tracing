CPP=g++
CPPFLAGS=-O3 -fopenmp -Isrc

HEADERS=$(wildcard src/*.h)

default: rt

all: rt

# Renderer unificado modular (Proyectos 1-5). Entrada: src/main.cpp
rt: src/main.cpp $(HEADERS) Makefile
	$(CPP) $(CPPFLAGS) -o rt src/main.cpp

clean:
	-rm -f rt rt.exe

.PHONY: default all clean
