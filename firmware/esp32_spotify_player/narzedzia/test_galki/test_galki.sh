#!/bin/bash
# WSL: odczyt galki EC11 na komputerze, bez plytki.
g++ -O2 -std=c++17 -Wall "$(dirname "$0")/test_galki.cpp" -o /tmp/test-galki && /tmp/test-galki
