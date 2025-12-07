#include "server.h"
#include "../common/chap_utils.h"

unordered_map<string, string> users = {
    {"alice", {"123123"}},
    {"asd", {"zxcvbnm"}},
    {"bob", {"qweasd"}}
};

string server::read_msg(int client_fd) {
    uint32_t length_network;
    int bytes_read = recv(client_fd, &length_network, sizeof(length_network), 0);

    if (bytes_read != sizeof(length_network)) {
        throw runtime_error("Failed to read message length\n");
    }

    // Convert from network byte order
    uint32_t length = ntohl(length_network);
    vector<char> buffer(length);
    bytes_read = recv(client_fd, buffer.data(), length, 0);

    if (bytes_read != length) {
        throw runtime_error("Failed to read data\n");
    }

    return string(buffer.begin(), buffer.end());
}
    
void server::write_msg(int client_fd, const json& message) {
    string message_str = message.dump();
    uint32_t length = htonl(message_str.length());

    send(client_fd, &length, sizeof(length), 0);
    send(client_fd, message_str.c_str(), message_str.length(), 0);
}

bool server::start() {    
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        cerr << "Socket creation failed\n";
        return false;
    }

    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        cerr << "Setsockopt failed\n";
        return false;
    }

    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        cerr << "Bind failed\n";
        return false;
    }
    if (listen(server_fd, 3) < 0) {
        cerr << "Listen failed\n";
        return false;
    }
 
    cout << "Server listening on port " << PORT << '\n';
    return true;
}
    
void server::run() {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
        
    while (true) {
        cout << "Waiting for connection...\n";
            
        int client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);
        if (client_fd < 0) {
            cerr << "Accept failed\n";
            continue;
        }
            
        cout << "Client connected: " << inet_ntoa(client_addr.sin_addr) << ":" << ntohs(client_addr.sin_port) << '\n';
        handle(client_fd);

        close(client_fd);
        cout << "Client disconnected\n\n";
    }
}

string server::challenge_gen() {
    const string chars = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dis(0, chars.size() - 1);

    string seed;
    for (int i = 0; i < 8; ++i) {
        seed += chars[dis(gen)];
    }
    return seed;
}

void server::handle(int client_fd) {
    try {
        while (true) {
            string request_str = read_msg(client_fd);
            json request = json::parse(request_str);
            cout << "Received: " << request.dump() << '\n';

            string username = request.value("username", "");
            json response;

            if (users.find(username) == users.end()) {
                response = {
                    {"type", "error"},
                    {"message", "User not found"}
                };
                write_msg(client_fd, response);
                continue;
            }

            string value = challenge_gen();
            int id = 0;

            response = {
                {"code", 1},
                {"id", id},
                {"value", value}
            };

            write_msg(client_fd, response);
            cout << "Sent challenge: " << response.dump() << '\n';

            request_str = read_msg(client_fd);
            request = json::parse(request_str);
            cout << "Received hash: " << request.dump() << '\n';

            string received_hash = request["value"];
            string check_hash = CHAPUtils::computeMD5(to_string(id) + users[username] + value);
            
            cout << "Hash recieved check: " << received_hash << '\n';
            cout << "Hash check:          " << check_hash << '\n';

            if (received_hash == check_hash) {
                response = {
                    {"code", 3},
                    {"id", request["id"]},
                    {"msg", "Welcome!"}
                };
                cout << "Authentication SUCCESS for " << username << '\n';
            } else {
                response = {
                    {"code", 4},
                    {"id", request["id"]},
                    {"msg", "Incorrect password! Try again!"}
                };
                cout << "Authentication FAILED for " << username << '\n';
            }
            write_msg(client_fd, response);
            cout << "Sent auth result: " << response.dump() << '\n\n';
        }
    } catch (const exception& e) {
        cerr << "Client handling error: " << e.what() << '\n';
        try {
            json error_response = {
                {"type", "error"},
                {"message", "Internal server error"}
            };
            write_msg(client_fd, error_response);
        } catch (...) {}
    }
}