#include "chat_server.h"
#include <sys/socket.h>
#include <sys/epoll.h>
#include <arpa/inet.h>

void Chat_Server::setup_socket() {
    // Create TCP over IPv4 socket and set it as non blocking
    server_fd = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);
    if (server_fd < 0) {
        LOG("Socket creation failed. Errorcode ", errno);
        exit(EXIT_FAILURE);
    }

    // Config socket
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    // Bind socket to port
    if (bind(server_fd, (sockaddr*)&addr, sizeof(addr)) < 0) {
        LOG("Cannot bind to the interface. Errorcode ", errno);
        exit(EXIT_FAILURE);
    }

    // Start listening
    if (listen(server_fd, MAX_CONN) < 0) {
        LOG("Listen operation on the socket failed. Errorcode ", errno);
        exit(EXIT_FAILURE);
    }
}

void Chat_Server::setup_epoll() {
    epoll_fd = epoll_create1(0);
    epoll_event ev{};
    ev.events = EPOLLIN;
    ev.data.fd = server_fd;

    epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &ev);
}

template <typename... Args>
void Chat_Server::LOG(Args&&... args) {
    std::stringstream sstr;
    auto thd_id = std::this_thread::get_id();
    sstr << thd_id << " - ";
    format_msg(sstr, std::forward<Args>(args)...);
    std::string final_msg = std::move(sstr).str();
    logger.post(final_msg);
}

void Chat_Server::send_msg_to_other_clients(int this_fd, int cli_id, char* buffer, int buf_len) {
    for (auto& p : client_info) {
        int fd = p.first;
        if (fd == this_fd)
            continue;
        int tmp = snprintf(buffer, CLIENT_ID_RES, "%02d >", cli_id);
        buffer[CLIENT_ID_RES-1] = ' ';
        send(fd, buffer, buf_len+CLIENT_ID_RES, 0);
    }
}

void Chat_Server::prepare_task(int fd) {
    std::packaged_task<void()> new_job([this, fd](){
        process_req(fd);
    });
    pool.post(new_job);
}

void Chat_Server::process_req(int fd) {
    char buff[256];
    while (true) {
        int cnt = recv(fd, buff+CLIENT_ID_RES, sizeof(buff), 0);
        int client_id = client_info[fd].id;
        if (cnt > 0) {
            LOG(cnt," bytes received from client with id - ", client_id);
            send_msg_to_other_clients(fd, client_id, buff, cnt);
        }
        else if (cnt == 0) {
            close(fd);
            client_info.erase(fd);
            LOG("Connection closed from client - ", client_id);
            break;
        }
        else {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                break;
            close(fd);
            LOG("Error reading data from client - ", client_id);
            break;
        }
    }
}

void Chat_Server::start_accepting_conn() {
    epoll_event events[MAX_EVENTS];
    while (true) {
        int n = epoll_wait(epoll_fd, events, MAX_EVENTS, -1);

        for (int i = 0; i < n; i++) {
            int fd = events[i].data.fd;

            if (fd == server_fd) {
                while (true) {
                    int client_fd = accept4(server_fd, nullptr, nullptr, SOCK_NONBLOCK);
                    if (client_fd < 0) {
                        if (errno != EAGAIN && errno != EWOULDBLOCK)
                            LOG("Failed to accept connection ", errno);
                        break;
                    }
                    
                    epoll_event ev{};
                    ev.events = EPOLLIN | EPOLLET;
                    ev.data.fd = client_fd;

                    epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &ev);
                    client_info[client_fd] = Client(CLIENT_CTR++);
                    LOG("New connection from client accepted on fd ", client_fd, " and id ", client_info[client_fd].id);
                }
            }

            else {
                prepare_task(fd);
            }
        }
    }
}

void Chat_Server::start_server() {
    setup_socket();
    setup_epoll();
    LOG("Started listening on the interface 0.0.0.0 and port ", port);
    start_accepting_conn();
}