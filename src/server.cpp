#include "chat.hpp"

#include <exception>
#include <iostream>

#include <arpa/inet.h>
#include <sys/socket.h>

int main(int argc, char* argv[]) {
    try {
        std::uint16_t port = parsePort(argc > 1 ? argv[1] : "9000");

        Socket listener(::socket(AF_INET, SOCK_STREAM, 0));
        if (listener.fd() < 0) throwErrno("socket");

        // 서버를 재시작할 때 "Address already in use"가 나지 않게 한다.
        int on = 1;
        if (::setsockopt(listener.fd(), SOL_SOCKET, SO_REUSEADDR, &on, sizeof on) < 0)
            throwErrno("setsockopt");

        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(port);
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // 이 컴퓨터에서만 접속 가능

        if (::bind(listener.fd(), reinterpret_cast<sockaddr*>(&address), sizeof address) < 0)
            throwErrno("bind");
        if (::listen(listener.fd(), 1) < 0) throwErrno("listen");
        std::cout << "포트 " << port << "에서 접속을 기다리는 중..." << std::endl;

        Socket client(::accept(listener.fd(), nullptr, nullptr));
        if (client.fd() < 0) throwErrno("accept");
        std::cout << "클라이언트가 접속했습니다. (종료: /quit)" << std::endl;

        runChat(client);
    } catch (const std::exception& e) {
        std::cerr << "오류: " << e.what() << '\n';
        return 1;
    }
}
