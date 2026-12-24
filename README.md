# TcpChat

터미널에서 하는 1:1 TCP 채팅. 코드를 한 줄씩 이해하는 것이 목표다.

## 빌드와 실행

```sh
cmake -S . -B build      # 준비
cmake --build build      # 빌드

./build/server           # 터미널 1 (먼저)
./build/client           # 터미널 2
```

`/quit`을 입력하면 끝난다. 기본 포트는 9000이고, 서버는 같은 컴퓨터에서 오는 접속만 받는다.

## 공부 진행 상황

- [x] `CMakeLists.txt`: 빌드 설정
- [ ] `src/server.cpp`: 연결을 받는 과정 (설명은 읽음, 복습 필요)
- [ ] `src/client.cpp`: 연결을 거는 과정
- [ ] `src/chat.hpp`: `Socket` 클래스
- [ ] `src/chat.cpp`: 메시지 형식, `poll` 루프

---

# 공부 노트

## 1. CMake (2026-12-24)

### CMake가 하는 일

CMake는 컴파일러가 아니라 **빌드 방법을 만들어 주는 도구**다.

```
CMakeLists.txt ──[ cmake -S . -B build ]──> build/Makefile
                                                 │
                                                 │  cmake --build build
                                                 ▼
                                make ──> c++ (컴파일, 링크) ──> server, client
```

| 명령 | 하는 일 |
|---|---|
| `cmake -S . -B build` | 지금 폴더(`.`)의 `CMakeLists.txt`를 읽고 `build/`에 `Makefile`을 만든다. 컴파일은 안 한다 |
| `cmake --build build` | `build/`의 `Makefile`대로 실제로 컴파일하고 링크한다 |
| `cmake --build build -v` | 실제로 실행되는 컴파일 명령까지 보여 준다 |

- 생성물은 전부 `build/`에 들어간다. 지워도 다시 만들 수 있어서 `.gitignore`에 넣는다.
- 소스나 `CMakeLists.txt`를 고친 뒤에는 `cmake --build build`만 다시 하면 된다. 바뀐 것과 그 영향을 받는 것만 다시 만든다.
- 이유 모를 빌드 오류가 나면 `rm -rf build` 후 처음부터 한다.

### CMakeLists.txt 한 줄씩

| 줄 | 뜻 |
|---|---|
| `cmake_minimum_required(VERSION 3.16)` | CMake 3.16 이상이 필요하다 |
| `project(TcpChat CXX)` | 프로젝트 이름과 언어(`CXX` = C++). 실행 파일 이름과는 관계없다 |
| `set(CMAKE_CXX_STANDARD 20)` | C++20을 쓴다 |
| `set(CMAKE_CXX_STANDARD_REQUIRED ON)` | 지원하지 않으면 낮은 버전으로 넘어가지 말고 오류를 낸다 |
| `set(CMAKE_CXX_EXTENSIONS OFF)` | `-std=gnu++20` 대신 표준인 `-std=c++20`을 쓴다 |
| `add_compile_options(-Wall -Wextra)` | 컴파일러 경고를 폭넓게 켠다 |
| `add_library(chat STATIC src/chat.cpp)` | `chat.cpp`로 정적 라이브러리 `libchat.a`를 만든다 |
| `add_executable(server src/server.cpp)` | `server.cpp`로 실행 파일 `server`를 만든다 |
| `target_link_libraries(server PRIVATE chat)` | `server`를 링크할 때 `libchat.a`를 넣는다 |

`client`도 `server`와 같은 방식이다. `chat`, `server`, `client`처럼 만들어 낼 대상을 **타깃**이라고 한다.

### 타깃 관계

```
src/chat.cpp ──────> libchat.a ───┬──────────────┐
                                  │              │
src/server.cpp ────────────────> server          │
src/client.cpp ───────────────────────────────> client
```

`chat.cpp`는 `server`와 `client`가 둘 다 쓴다. 라이브러리로 만들어서 한 번만 컴파일하고 양쪽에 링크한다.

### 직접 명령으로 하면

| CMake | 대응하는 명령 |
|---|---|
| `add_library(chat STATIC ...)` | `g++ -c`로 `.o`를 만들고 `ar rcs`로 묶기 |
| `add_executable(server ...)` | `g++ -c`로 `.o`를 만들고 `g++ ... -o server`로 링크 |
| `target_link_libraries(server PRIVATE chat)` | 위 링크 명령에 `libchat.a` 추가 |

`target_link_libraries`가 없으면 `undefined reference to runChat(...)` 오류가 난다. `server.cpp`는 `runChat`을 부르기만 하고 본체는 `chat.cpp`에 있기 때문이다.

```sh
nm -C build/CMakeFiles/server.dir/src/server.cpp.o | grep runChat   # U: 빈칸
nm -C build/libchat.a | grep runChat                                # T: 본체가 있음
nm -C build/server | grep runChat                                   # T: 링크로 채워짐
cat build/CMakeFiles/server.dir/link.txt                            # CMake가 만든 실제 링크 명령
```

### 빌드 출력 읽기

| 출력 | 뜻 |
|---|---|
| `Building CXX object ...` | 컴파일 중. 여기서 나는 오류는 대개 그 `.cpp`나 포함된 헤더의 문제 |
| `Linking CXX ...` | 라이브러리로 묶거나 링크하는 중. 여기서 나는 오류는 대개 함수 본체를 못 찾은 문제 |
| `Built target ...` | 타깃 완성 |

## 2. 정적 라이브러리와 동적 라이브러리 (2026-12-24)

- **정적(`.a`)**: 링크할 때 함수 코드를 실행 파일에 복사한다. 이 프로젝트의 `chat`이 이 방식이다.
- **동적(`.so`)**: 실행 파일에는 라이브러리 이름만 적고, 코드는 실행할 때 가져온다.

그림과 실습은 [libtest](https://github.com/rlawngh/libtest)에 정리했다.

## 3. server.cpp 훑어보기 (2026-12-24)

```
server: socket → bind → listen → accept ─┐
                                         ├→ runChat() (양쪽이 같은 코드)
client: socket → connect ────────────────┘
```

| 함수 | 하는 일 |
|---|---|
| `socket` | 소켓을 만들고 fd(커널이 관리하는 소켓을 가리키는 번호)를 받는다 |
| `bind` | 소켓에 내 주소와 포트를 붙인다 |
| `listen` | 접속을 받는 소켓으로 바꾼다 |
| `accept` | 접속이 올 때까지 기다렸다가, 그 상대와 대화할 **새 소켓**을 돌려준다 |

복습 질문: `listener`와 `client`는 왜 서로 다른 소켓이어야 할까?
