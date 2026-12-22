#include "chat.hpp"

#include <exception>
#include <iostream>
#include <stdexcept>

#include <arpa/inet.h>
#include <sys/socket.h>

int main(int argc, char* argv[]) {
    try {
        const char* ip = argc > 1 ? argv[1] : "127.0.0.1";
        std::uint16_t port = parsePort(argc > 2 ? argv[2] : "9000");

        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(port);
        if (::inet_pton(AF_INET, ip, &address.sin_addr) != 1)
            throw std::runtime_error(std::string("잘못된 IPv4 주소입니다: ") + ip);

        Socket server(::socket(AF_INET, SOCK_STREAM, 0));
        if (server.fd() < 0) throwErrno("socket");
        if (::connect(server.fd(), reinterpret_cast<sockaddr*>(&address), sizeof address) < 0)
            throwErrno("connect");
        std::cout << "서버에 접속했습니다. (종료: /quit)" << std::endl;

        runChat(server);
    } catch (const std::exception& e) {
        std::cerr << "오류: " << e.what() << '\n';
        return 1;
    }
}
