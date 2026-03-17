To compile the server run:

clang++ -std=c++17 server.cpp graph.cpp utils.cpp -o server \
 -I/opt/homebrew/include -L/opt/homebrew/lib -lboost_system
