
CXX = g++
CXXFLAGS = -std=c++17 -I. $(shell mariadb_config --cflags)
LIBS = $(shell mariadb_config --libs) -lsodium

SRC = main.cpp $(wildcard models/*.cpp interfaces/*.cpp services/*.cpp data/*.cpp)

# Configurações específicas do Termux
ifdef TERMUX_VERSION
CXX = clang++
LIBS += -Wl,-rpath,$(PREFIX)/lib/aarch64-linux-android
endif

app: $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o app $(LIBS)

clean:
	rm -f app
