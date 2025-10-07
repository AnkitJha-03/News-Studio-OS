# Compiler and flags
CXX = g++
CXXFLAGS = -Wall -std=c++17 -pthread -lrt

# Source files
REPORTERS = reporters/reporter1.cpp reporters/reporter2.cpp reporters/reporter3.cpp
READERS   = readers/reader1.cpp readers/reader2.cpp
OTHER     = editor.cpp advertiser.cpp screen.cpp

# Executables
EXES = editor advertiser screen reader1 reader2 reporter1 reporter2 reporter3

all: $(EXES)

# Compile main files
editor: editor.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

advertiser: advertiser.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

screen: screen.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

# Compile reporters
reporter1: reporters/reporter1.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

reporter2: reporters/reporter2.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

reporter3: reporters/reporter3.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

# Compile readers
reader1: readers/reader1.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

reader2: readers/reader2.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

# Run all programs in separate terminals
run: all
	gnome-terminal -- ./editor &
	sleep 2
	gnome-terminal -- ./reporter1 &
	gnome-terminal -- ./reporter2 &
	gnome-terminal -- ./reporter3 &
	gnome-terminal -- ./advertiser &
	gnome-terminal -- ./reader1 &
	gnome-terminal -- ./reader2 &
	gnome-terminal -- ./screen &

# Clean all executables
clean:
	rm -f $(EXES) /tmp/r1-pipe /tmp/r2-pipe /tmp/r3-pipe