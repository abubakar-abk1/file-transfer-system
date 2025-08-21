#include <iostream>
#include <sys/socket.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <fstream>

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

    sockaddr_in client_addr{};
    socklen_t addrlen = sizeof(client_addr);
    int client_fd = accept(server_fd, (sockaddr*)&client_addr, &addrlen);
    if (client_fd < 0) {
        perror("accept failed");
        close(server_fd);
        return 1;
    }

    // --- Receive filename ---
    uint32_t name_len;
    recv(client_fd, &name_len, sizeof(name_len), 0);
    std::string filename(name_len, '\0');
    recv(client_fd, filename.data(), name_len, 0);

    std::ofstream file("recv_" + filename, std::ios::binary);
    if (!file) {
        perror("file not open");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    // --- Receive file contents ---
    char buffer[1024];
    ssize_t bytes_received;
    while ((bytes_received = recv(client_fd, buffer, sizeof(buffer), 0)) > 0) {
        file.write(buffer, bytes_received);
    }

    file.close();
    close(client_fd);
    close(server_fd);

   std::cout << "File received and saved as recv_" << filename << "\n";
    return 0;
}
