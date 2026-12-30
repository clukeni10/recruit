CXX = clang++
CXXFLAGS = -std=c++17 -I. $(shell mariadb_config --cflags)
LIBS = $(shell mariadb_config --libs) -Wl,-rpath,$(PREFIX)/lib/aarch64-linux-android -lsodium
SRC = main.cpp $(wildcard models/*.cpp interfaces/*.cpp services/*.cpp data/*.cpp)

app: $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o app $(LIBS)

clean:
	rm -f app