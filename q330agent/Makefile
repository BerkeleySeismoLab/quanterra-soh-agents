include ../Make.PostgreSQL.include
LIB330 = ../lib330

q330soh2db: main.o config.o util.o qdp.o sohparameter.o database.o stationthread.o
	gcc -g -fno-operator-names -o q330soh2db main.o config.o util.o sohparameter.o qdp.o  database.o stationthread.o -L $(LIB330) -L $(PQ_LIB) -l330 -pthread -lm -lstdc++ -lpq

config.o: config.cpp
	gcc -g -fno-operator-names -c -o config.o config.cpp  -I $(LIB330) -L $(LIB330) -l330 -pthread -lm -std=c++11

main.o: main.cpp util.h
	gcc -g -fno-operator-names -c -o main.o main.cpp -I $(PQ_INC) -I $(LIB330) -L $(LIB330) -l330 -pthread -lm -std=c++11


util.o: util.cpp util.h
	gcc -g -fno-operator-names -c -o util.o util.cpp -I $(LIB330) -L $(LIB330) -l330 -pthread -lm -std=c++11

sohparameter.o: sohparameter.cpp sohparameter.h
	gcc -g -fno-operator-names -c -o sohparameter.o sohparameter.cpp -I -pthread -lm -std=c++11

qdp.o: qdp.cpp qdp.h
	gcc -g -fno-operator-names -c -o qdp.o qdp.cpp -I $(LIB330) 


database.o: database.cpp database.h sohparameter.h
	gcc -g -fno-operator-names -c -o database.o database.cpp -I $(PQ_INC) -pthread -lm -std=c++11

stationthread.o: stationthread.cpp stationthread.h
	gcc -g -fno-operator-names -c -o stationthread.o stationthread.cpp -I $(PQ_INC) -std=c++11

clean:
	rm -rf *.o q330soh2db
