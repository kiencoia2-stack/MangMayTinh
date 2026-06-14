#include <iostream>
#include <string>
#include <thread>
#include <sstream>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "protocol.h"

using namespace std;

// Luồng nhận dữ liệu liên tục từ Server
void receive_thread(int sock) {
    char buffer[4096];
    while (true) {
        uint32_t type;
        // 1. Đọc 4 byte nhận dạng bản tin (Type)
        int n = recv(sock, &type, sizeof(type), 0);
        if (n <= 0) {
            cout << "\n[He thong] Mat ket noi den Server." << endl;
            exit(0);
        }
        type = ntohl(type); // Chuyển từ Network sang Host byte order

        // Xử lý bản tin Teardown (Type 2)
        if (type == 2) {
            cout << "\n[He thong] Doi tac da dong ket noi (Teardown). Ket thuc." << endl;
            close(sock);
            exit(0);
        } 
        // Xử lý bản tin Data Exchange (Type 1)
        else if (type == 1) {
            uint32_t length;
            // 2. Đọc tiếp 4 byte độ dài dữ liệu (Length)
            recv(sock, &length, sizeof(length), 0);
            length = ntohl(length);
            
            // 3. Đọc chính xác nội dung text dựa trên Length
            memset(buffer, 0, sizeof(buffer));
            recv(sock, buffer, length, 0);
            
            cout << "\n[Doi tac]: " << buffer << "\n> " << flush;
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Cu phap: " << argv[0] << " <port_cua_minh>" << endl;
        return 1;
    }
    int my_port = stoi(argv[1]);

    // Tạo socket lắng nghe cuộc gọi tới (đóng vai trò Callee khi cần)
    int listen_sock = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(listen_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in my_addr;
    my_addr.sin_family = AF_INET;
    my_addr.sin_addr.s_addr = INADDR_ANY;
    my_addr.sin_port = htons(my_port);
    bind(listen_sock, (struct sockaddr*)&my_addr, sizeof(my_addr));
    listen(listen_sock, 1);

    // Thêm một biến cờ hiệu toàn cục hoặc trong main để kiểm tra trạng thái
    bool is_connected = false; 

    // Chạy luồng nền chấp nhận kết nối tự động từ Server chuyển tiếp tới (Đóng vai trò B)
    int session_sock = -1;
    thread accept_th([&]() {
        struct sockaddr_in client_addr;
        socklen_t addr_len = sizeof(client_addr);
        int sock = accept(listen_sock, (struct sockaddr*)&client_addr, &addr_len);
        if (sock >= 0) {
            session_sock = sock;
            is_connected = true; // Đánh dấu đã vào cuộc gọi
            
            // Xóa dòng lệnh cũ và in thông báo cài đặt cuộc gọi thành công lên màn hình B ngay lập tức
            cout << "\n[He thong] Co cuoc goi den tu Server!" << endl;
            cout << "[He thong] Bat dau nhan tin (Nhan Ctrl+C de thoat)\n> " << flush;
            
            thread(receive_thread, session_sock).detach();
        }
    });
    accept_th.detach();

    cout << "Nhap lenh (vd: remote-chat <server_ip>:<server_port> <client_b_ip>:<client_b_port>)\n> " << flush;
    string input;
    
    while (getline(cin, input)) {
        if (input.empty()) continue;

        if (session_sock == -1 && input.rfind("remote-chat", 0) == 0) {
            stringstream ss(input);
            string cmd, server_target, client_target;
            ss >> cmd >> server_target >> client_target;

            // Phân tách IP:Port của Server
            size_t pos1 = server_target.find(':');
            string server_ip = server_target.substr(0, pos1);
            int server_port = stoi(server_target.substr(pos1 + 1));

            // Phân tách IP:Port của Client B
            size_t pos2 = client_target.find(':');
            string b_ip = client_target.substr(0, pos2);
            int b_port = stoi(client_target.substr(pos2 + 1));

            // Kết nối tới Relay Server
            int sock = socket(AF_INET, SOCK_STREAM, 0);
            struct sockaddr_in srv_addr;
            srv_addr.sin_family = AF_INET;
            srv_addr.sin_addr.s_addr = inet_addr(server_ip.c_str());
            srv_addr.sin_port = htons(server_port);

            if (connect(sock, (struct sockaddr*)&srv_addr, sizeof(srv_addr)) < 0) {
                cout << "[Loi] Khong the ket noi toi Server." << endl;
                continue;
            }

            // Gửi bản tin Connection Setup (Type 0) đúng chuẩn đề bài
            uint32_t type = htonl(0); 
            send(sock, &type, sizeof(type), 0);
            
            // Gửi địa chỉ IP (4 byte) và Port (2 byte) của B
            uint32_t b_ip_bin = inet_addr(b_ip.c_str());
            uint16_t b_port_bin = htons(b_port);
            send(sock, &b_ip_bin, sizeof(b_ip_bin), 0);
            send(sock, &b_port_bin, sizeof(b_port_bin), 0);

            cout << "[He thong] Da gui Setup den Server. Cho xac nhan..." << endl;
            session_sock = sock;
            thread(receive_thread, session_sock).detach();
            cout << "[He thong] Bat dau nhan tin (Nhan Ctrl+C de thoat)\n> " << flush;
        } 
        else if (session_sock != -1) {
            // GỬI TIN NHẮN CHAT CHUẨN ĐỊNH DẠNG: Type (1) + Length + Data
            uint32_t type = htonl(1); // Type 1: Data exchange
            uint32_t length = htonl(input.length());

            send(session_sock, &type, sizeof(type), 0);
            send(session_sock, &length, sizeof(length), 0);
            send(session_sock, input.c_str(), input.length(), 0);
            cout << "> " << flush;
        } else {
            cout << "Chua thiet lap cuoc goi. Vui long dung lenh remote-chat!\n> " << flush;
        }
    }

    return 0;
}