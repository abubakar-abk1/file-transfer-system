#include <iostream>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fstream>
#include <stdio.h>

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

    std::string filename = "test.txt";
    std::ifstream file(filename, std::ios::binary);

    if(!file) {
        std::cerr<<"file does not exist.";
        return 1;
    }

    uint32_t name_len = filename.size();
    send(client_fd, &name_len, sizeof(name_len),0);
    send(client_fd, filename.c_str(), name_len,0);

    char buffer[1024];
    while(file.read(buffer, sizeof(buffer)) || file.gcount() > 0){
        send(client_fd, buffer, file.gcount(),0);
    }

    file.close();
    std::cout<<"file uploded successfully";

    close(client_fd);


}