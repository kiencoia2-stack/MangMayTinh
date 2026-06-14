#include <iostream>
#include <thread>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

using namespace std;

// Hàm chuyển tiếp dữ liệu một chiều từ socket này sang socket kia
void relay_stream(int from_sock, int to_sock) {
    char buffer[4096];
    while (true) {
        int bytes_received = recv(from_sock, buffer, sizeof(buffer), 0);
        if (bytes_received <= 0) {
            // Nếu một bên ngắt kết nối đột ngột, gửi báo hiệu Teardown (Type 2) sang bên kia
            uint32_t teardown_type = htonl(2);
            send(to_sock, &teardown_type, sizeof(teardown_type), 0);
            break;
        }
        // Chuyển tiếp nguyên vẹn toàn bộ gói tin sang bên nhận
        send(to_sock, buffer, bytes_received, 0);
    }
    close(from_sock);
    close(to_sock);
}

void handle_client(int caller_sock) {
    uint32_t type;
    // Đọc gói tin Setup đầu tiên (Type 0)
    if (recv(caller_sock, &type, sizeof(type), 0) <= 0) {
        close(caller_sock);
        return;
    }

    // Đọc tiếp thông tin IP (4 byte) và Port (2 byte) của Client B
    uint32_t b_ip;
    uint16_t b_port;
    recv(caller_sock, &b_ip, sizeof(b_ip), 0);
    recv(caller_sock, &b_port, sizeof(b_port), 0);

    // Thiết lập kết nối từ Server tới Client B
    int callee_sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in callee_addr;
    callee_addr.sin_family = AF_INET;
    callee_addr.sin_addr.s_addr = b_ip;
    callee_addr.sin_port = b_port;

    cout << "[Server] Dang thiet lap kenh kết nối toi Client B..." << endl;
    if (connect(callee_sock, (struct sockaddr*)&callee_addr, sizeof(callee_addr)) < 0) {
        cout << "[Server] Khong the ket noi toi Client B." << endl;
        close(caller_sock);
        return;
    }
    cout << "[Server] Ket noi thanh cong! Bat dau chuyen tiep tin nhan." << endl;

    // Tạo 2 luồng chuyển tiếp dữ liệu song song hai chiều (A -> B và B -> A)
    thread t1(relay_stream, caller_sock, callee_sock);
    thread t2(relay_stream, callee_sock, caller_sock);
    t1.detach();
    t2.detach();
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Cu phap: " << argv[0] << " <port_server>" << endl;
        return 1;
    }
    int port = stoi(argv[1]);

    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr));
    listen(server_sock, 10);
    cout << "[Server] Chat Relay Server dang chay tai port " << port << "..." << endl;

    while (true) {
        struct sockaddr_in client_addr;
        socklen_t addr_len = sizeof(client_addr);
        int client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &addr_len);
        if (client_sock >= 0) {
            thread(handle_client, client_sock).detach();
        }
    }
    return 0;
}