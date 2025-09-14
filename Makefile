# Source:
# https://www.devdungeon.com/content/compiling-sqlite3-c
main: main.cpp sqlite3.o
# `-I` includes the path to sqlite3.h
	$(CXX) -o main main.cpp sqlite3.o -Isqlite-amalgamation-3500400/

sqlite3.o:
# `-c`: compile only, no linking - only generate object code
	gcc sqlite-amalgamation-3500400/sqlite3.c -c

clean:
	rm -f sqlite3.o main
