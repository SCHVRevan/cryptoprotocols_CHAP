#include "client.h"
#include "../common/chap_utils.h"

string client::read_msg() {
    uint32_t length_network;
    int bytes_read = recv(sock_fd, &length_network, sizeof(length_network), 0);
    if (bytes_read != sizeof(length_network)) {
        throw runtime_error("Failed to read message length");
    }

    uint32_t length = ntohl(length_network);

    vector<char> buffer(length);
    bytes_read = recv(sock_fd, buffer.data(), length, 0);
    if (bytes_read != length) {
        throw runtime_error("Failed to read JSON data");
    }

    return string(buffer.begin(), buffer.end());
}
    
void client::write_msg(const json& message) {
    string message_str = message.dump();
    uint32_t length = htonl(message_str.length());

    send(sock_fd, &length, sizeof(length), 0);
    send(sock_fd, message_str.c_str(), message_str.length(), 0);
}

bool client::conn() {
    // Socket create
    sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd == -1) {
        cerr << "Socket creation failed" << '\n';
        return false;
    }

    // Address setting
    struct sockaddr_in serv_addr;
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);

    if (inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr) <= 0) {
        cerr << "Invalid address\n";
        return false;
    }

    // Connecting
    if (connect(sock_fd, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        cerr << "Connection failed\n";
        return false;
    }

    cout << "Connected to server " << SERVER_IP << ":" << PORT << '\n';
    return true;
}

bool client::auth(const string& username, const string& pwd) {
    json request = {
        {"username", username}
    };

    write_msg(request);
    cout << "Sent authentication request\n";

    string response_str = read_msg();
    json challenge = json::parse(response_str);

    if (challenge["type"] == "error") {
        cout << "Authentication failed: " << challenge["message"] << '\n';
        return false;
    }

    if (challenge["code"] == 1) {
        cout << "Challenge received: " << challenge.dump() << '\n';

        string input = to_string(challenge["id"]) + pwd;
        input += challenge["value"];

        string hash = CHAPUtils::computeMD5(input);
                
        int id = challenge["id"];
        json chap_resp = {
            {"code", 2},
            {"id", id},
            {"value", hash}
        };

        write_msg(chap_resp);
        cout << "Sent CHAP response\n";

        string response_str = read_msg();
        json response = json::parse(response_str);

        cout << response["msg"] << '\n';
        return response["code"] == 3;
    }
    
    cout << "Unexpected response from server\n";
    return false;
}
    
void client::disconn() {
    json request = {
        {"action", "exit"}
    };
    write_msg(request);
}