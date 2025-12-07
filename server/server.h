#ifndef SERVER_H
#define SERVER_H

#include <iostream>
#include <string>
#include <cstring>
#include <random>
#include <sys/socket.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <nlohmann/json.hpp>
#include <vector>
#include <unordered_map>
#include <fstream>

using json = nlohmann::json;
using namespace std;

#define PORT 8080
#define BUFFER_SIZE 4096
#define USERS_FILE "users.json"

class server {
private:
    int server_fd;
    
    string read_msg(int client_fd);
    void write_msg(int client_fd, const json& message);
    void handle(int client_fd);

public:
    server() : server_fd(-1) {}
    ~server() {
        if (server_fd != -1) {
            close(server_fd);
        }
    }

    bool start();
    void run();
    string challenge_gen();
};

#endif