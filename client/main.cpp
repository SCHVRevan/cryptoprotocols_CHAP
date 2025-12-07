#include "client.h"
#include <limits>

int main() {
    client client;
    
    if (!client.conn()) {
        return 1;
    }

    int choice;
    
    while (true) {
        cout << "\n1. Authenticate\n2. Exit\n\n> ";
     
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input. Please enter a number 1-2.\n";
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        if (choice < 1 || choice > 2) {
            cout << "Invalid choice. Please select 1-2.\n";
            continue;
        }
        
        if (choice == 2) {
            client.disconn();
            break;
        }
        
        if (choice == 1) {
            string username, pwd;
            cout << "Username: ";
            getline(cin, username);
            cout << "Password: ";
            getline(cin, pwd);
            client.auth(username, pwd);
        }
    }
    
    return 0;
}