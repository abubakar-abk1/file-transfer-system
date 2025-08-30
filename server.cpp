#include <iostream>
#include <sys/socket.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <fstream>
#include <thread>
#include <mutex>
#include <stdio.h>

std::mutex mtx;

void options(int client_fd);
void recv_file(int client_fd);
void send_file(int client_fd);

int main() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket creation failed");
        return 1;
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(8081);

    if (bind(server_fd, (sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 5) < 0) {
        perror("listen failed");
        close(server_fd);
        return 1;
    }
    std::cout << "Server listening...\n";
    
    while(true){
        sockaddr_in client_addr{};
        socklen_t addrlen = sizeof(client_addr);
        int client_fd = accept(server_fd, (sockaddr*)&client_addr, &addrlen);

    if (client_fd < 0){
        perror("accept failed");
        continue;
    }
    std::cout<<"new client accepted\n";

    std::thread t1(options, client_fd);
    t1.detach();
    
    }

    close(server_fd);
}

void options(int client_fd){
    while(true) {
        int choice;
        recv(client_fd, &choice, sizeof(choice),0);
        
        switch (choice) {
        case 1: recv_file(client_fd); break;
        case 2: send_file(client_fd); break;
        case 3: close(client_fd); break;
            default:
                break;
        }
    }
}

void recv_file(int client_fd){
    uint32_t name_len;
    recv(client_fd, &name_len, sizeof(name_len), 0);
    std::string filename(name_len, '\0');
    recv(client_fd, filename.data(), name_len, 0);
    size_t total_size;
    recv(client_fd,&total_size,sizeof(total_size),0);

    std::ofstream file("recv_" + filename, std::ios::binary);
    if (!file) {
        perror("file not open");
        close(client_fd);
        return;
    }

    // --- Receive file contents ---
    char buffer[1024];
    int receive;
    int bytes_received = 0;
    while (bytes_received < total_size) {
        receive = recv(client_fd, buffer, sizeof(buffer), 0);
        file.write(buffer, bytes_received);
        bytes_received += receive;
        std::cout<<bytes_received<<"/"<<total_size<<" byte recieved\n";
    }
    std::cout<<"sent now\n";

    file.close();
    std::cout<<"after file close\n";

   std::cout << "File received and saved as recv_" << filename << "\n";
}

void send_file(int client_fd){
    uint32_t name_len;
    recv(client_fd, &name_len, sizeof(name_len), 0);
    std::string filename(name_len, '\0');
    recv(client_fd, filename.data(), name_len, 0);
    std::ifstream file(filename, std::ios::binary);

    file.seekg(0, std::ios::end);
    size_t total_size = file.tellg();
    file.seekg(0);
    send(client_fd, &total_size, sizeof(total_size),0);

    if(!file) {
        std::cerr<<"file does not exist.\n";
        return;
    }

    char buffer[1024];
    while(file.read(buffer, sizeof(buffer)) || file.gcount() > 0){
        send(client_fd, buffer, file.gcount(),0);
    }

    file.close();
    std::cout<<"file sent successfully\n";

}
