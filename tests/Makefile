CC=/usr/bin/clang
CFLAGS=-I../dbc/include -std=gnu2x -D DBC_SUPPRESS_EARLY_OUTPUT=1 -g
DBCSRC=../dbc/build.c
DBCOBJ=build.o

CXX=/usr/bin/clang++
CXXFLAGS=-I../dbc/include -std=c++20 -D DBC_SUPPRESS_EARLY_OUTPUT=1 -g

C_SOURCES=$(wildcard *.c)
C_BINARIES=$(C_SOURCES:.c=.test)
CXX_SOURCES=$(wildcard *.cpp)
CXX_BINARIES=$(CXX_SOURCES:.cpp=.test)
ALL_BINARIES=$(C_BINARIES) $(CXX_BINARIES)

all: $(ALL_BINARIES)

$(DBCOBJ): $(DBCSRC)
	$(CC) -c $(CFLAGS) $(DBCSRC) -o $(DBCOBJ)

%.test: %.c $(DBCOBJ)
	$(CC) $(CFLAGS) $(DBCOBJ) $< -o $@ -lm

%.test: %.cpp $(DBCOBJ)
	$(CXX) $(CXXFLAGS) $(DBCOBJ) $< -o $@ -lm

run: $(ALL_BINARIES)
	@for test in $^; do \
		if ./$$test; then \
			echo "$$test: passed"; \
		else \
			echo "$$test: failed"; \
		fi; \
	done

clean:
	rm -f $(ALL_BINARIES)
	rm -f $(DBCOBJ)