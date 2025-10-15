all: process.cpp mmu.cpp master.cpp sched.cpp server
	g++ master.cpp -o master -std=c++11
	g++ sched.cpp -o scheduler -std=c++11
	g++ mmu.cpp -o mmu -std=c++11
	g++ process.cpp -o process -std=c++11

server: server/server.cpp server/sim_wrapper.cpp
	g++ -std=c++17 -Iserver/includes server/server.cpp server/sim_wrapper.cpp -o server/vm-simulator-server -lpthread
	@echo "Virtual Memory Simulator server built successfully!"
	@echo "Run with: ./server/vm-simulator-server"

clean:
	rm -f process master scheduler mmu
	rm -f server/vm-simulator-server

.PHONY: server clean