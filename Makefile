ARGS = -std=c++20 -Wall -Werror
all: clean
	g++ serialize.cpp $(ARGS) -c -o serialize.o
	g++ deserialize.cpp $(ARGS) -c -o deserialize.o
	ar rcs libpropfile.a serialize.o deserialize.o
clean:
	rm libpropfile.a *.o || true