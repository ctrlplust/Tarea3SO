CXXFLAGS = -Wall -Wextra -std=c++17

simulador: main.cpp disco.hpp
	g++ $(CXXFLAGS) main.cpp -o simulador -lpthread

# segundos de 50 ms para probar rápido
rapido: main.cpp disco.hpp
	g++ $(CXXFLAGS) -DTICK_MS=50 main.cpp -o simulador -lpthread

test: test.cpp disco.hpp
	g++ $(CXXFLAGS) test.cpp -o test && ./test

clean:
	rm -f simulador test

.PHONY: rapido test clean
