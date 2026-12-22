#pragma once

#include <cstdint>
#include <string>
#include <utility>

#include <unistd.h>

// 소켓 fd를 소유하고, 소멸할 때 자동으로 닫는다.
class Socket {
public:
    explicit Socket(int fd) : fd_(fd) {}
    ~Socket() { if (fd_ >= 0) ::close(fd_); }

    Socket(Socket&& other) noexcept : fd_(std::exchange(other.fd_, -1)) {}
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;
    Socket& operator=(Socket&&) = delete;

    int fd() const { return fd_; }

private:
    int fd_;
};

// errno 내용을 담은 예외를 던진다.
[[noreturn]] void throwErrno(const char* what);

// "1" ~ "65535" 문자열을 포트 번호로 바꾼다.
std::uint16_t parsePort(const std::string& text);

// 키보드 입력은 상대에게 보내고, 받은 메시지는 화면에 출력한다.
// /quit, 입력 종료(Ctrl+D), 상대의 연결 종료 시 반환한다.
void runChat(const Socket& peer);
