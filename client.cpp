#include <iostream>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fstream>
#include <stdio.h>

void upload_file(int client_fd);
void download_file(int client_fd);

int main(){
    int client_fd = socket(AF_INET, SOCK_STREAM,0);

    if(client_fd < 0){
        perror("socket creation failed");
        return 1;
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8081);
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr);

    if(connect(client_fd, (sockaddr*) &server_addr, sizeof(server_addr)) < 0) {
        perror("failed to connect.");
        return 1;
    }
    std::cout<<"-----connected to server-----\n";

    while(true) {
        int choice;
        std::cout<<"1. Upload file\n"
                <<"2. Download file\n"
                <<"3. exit\n"
                <<"-> ";
    std::cin>>choice;

    switch (choice)
    {
    case 1:
        send(client_fd, &choice,sizeof(choice),0);
        upload_file(client_fd);
        break;
    case 2:
        send(client_fd, &choice,sizeof(choice),0);
        download_file(client_fd);
        break;
    case 3:
        send(client_fd, &choice,sizeof(choice),0);
        close(client_fd);
        return 1;
        break;
    default:
        std::cout<<"invalid input\n";
        break;
    }
    

    }

}

void upload_file(int client_fd){
    std::cout<<"enter the filename:- ";
    std::string filename;
    std::getline(std::cin>>std::ws, filename);
    std::ifstream file(filename, std::ios::binary);

    if(!file) {
        std::cerr<<"file does not exist.";
        return;
    }

    uint32_t name_len = filename.size();
    file.seekg(0, std::ios::end);
    size_t total_size = file.tellg();
    file.seekg(0);

    send(client_fd, &name_len, sizeof(name_len),0);
    send(client_fd, filename.c_str(), name_len,0);
    send(client_fd, &total_size, sizeof(total_size),0);

    char buffer[1024];
    int byte_send = 0;
    while(file.read(buffer, sizeof(buffer)) || file.gcount() > 0){
        send(client_fd, buffer, file.gcount(),0);
        byte_send += file.gcount();
        std::cout<<byte_send<<"/"<<total_size<<" byte sent\n";
    }

    file.close();
    std::cout<<"file uploded successfully\n\n";

}

void download_file(int client_fd) {
    std::cout<<"enter the filename:- ";
    std::string filename;
    std::cin>>filename;
    uint32_t name_len = filename.size();
    send(client_fd, &name_len, sizeof(name_len),0);
    send(client_fd, filename.c_str(), name_len,0);
    size_t total_size;
    recv(client_fd, &total_size, sizeof(total_size),0);

    std::ofstream file("recv_" + filename, std::ios::binary);
    if (!file) {
        perror("file not open");
        return;
    }

    // --- Receive file contents ---
    char buffer[1024];
    ssize_t bytes_received;
    int received;
    while (bytes_received < total_size) {
        received = recv(client_fd, buffer, sizeof(buffer), 0);
        file.write(buffer, bytes_received);
        bytes_received += received;
        std::cout<<bytes_received<<"/"<<total_size<<" bytes downloaded\n";
    }

    file.close();
    std::cout << "File received and saved as recv_" << filename << "\n\n";
}