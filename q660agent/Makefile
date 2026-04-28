include ../Make.PostgreSQL.include
LIB660  = ../lib660

INCLUDE = -I $(LIB660)/lib660/ -I $(LIB660)/q660util/ -I $(PQ_INC)

q660soh2db: main.o config.o util.o q660soh.o sohparameter.o database.o stationthread.o
	gcc -g -fno-operator-names -o q660soh2db  main.o config.o util.o sohparameter.o q660soh.o  database.o stationthread.o -L$(LIB660)/lib660 -l:lib660.a  -L $(PQ_LIB) -pthread -lm -lstdc++ -lpq 

config.o: config.cpp
	gcc -g -fno-operator-names -c -o config.o config.cpp $(INCLUDE)  -pthread -lm -std=c++11

main.o: main.cpp util.h
	gcc -g -fno-operator-names -c -o main.o main.cpp $(INCLUDE) -pthread -lm -std=c++11


util.o: util.cpp util.h
	gcc -g -fno-operator-names -c -o util.o util.cpp $(INCLUDE) -pthread -lm -std=c++11

sohparameter.o: sohparameter.cpp sohparameter.h
	gcc -g -fno-operator-names -c -o sohparameter.o sohparameter.cpp -pthread -lm -std=c++11

q660soh.o: q660soh.cpp q660soh.h
	gcc -g -fno-operator-names -c -o q660soh.o q660soh.cpp $(INCLUDE)


database.o: database.cpp database.h sohparameter.h
	gcc -g -fno-operator-names -c -o database.o database.cpp $(INCLUDE) -pthread -lm -std=c++11

stationthread.o: stationthread.cpp stationthread.h
	gcc -g -fno-operator-names -c -o stationthread.o stationthread.cpp $(INCLUDE) -std=c++11

clean:
	rm -rf *.o q660soh2db
