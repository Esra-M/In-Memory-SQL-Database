
all:
	g++ -std=c++2b main.cpp database.cpp parsing.cpp execution.cpp -o database

%.sql: all
	./database < $@

save: all
	./database save $(FILE)

load: all
	./database load $(FILE) $(SQL)
