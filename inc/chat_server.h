#include <thread>
#include <condition_variable>
#include <queue>
#include <map>
#include <semaphore>
#include <chrono>
#include "thread_pool.h"
#include "async_logger.h"

constexpr int MAX_CONN = 16;
constexpr int MAX_EVENTS = 16;
constexpr int MAX_THREADS = 4;
constexpr int CLIENT_ID_RES = 5;

static int CLIENT_CTR = 1;

struct Client {
    int id;
    Client() = default;
    Client(int _id) : id(_id) {}
};

class Chat_Server {
private:
    Thread_Pool pool;
    Async_Logger logger;
    std::map<int, Client> client_info;
    int server_fd;
    int epoll_fd;
    uint16_t port;

    void setup_socket();
    void setup_epoll();
    void send_msg_to_other_clients(int this_fd, int cli_id, char* buffer, int buf_len);
    void prepare_task(int fd);
    void process_req(int fd);
    void start_accepting_conn();
    void format_msg(std::stringstream& sstr) {
        sstr << std::endl;
    }

    template <typename T, typename... Args>
    void format_msg(std::stringstream& sstr, T&& first, Args&&... rest_args) {
        sstr << std::forward<T>(first);
        format_msg(sstr, std::forward<Args>(rest_args)...);
    }

    template <typename... Args>
    void LOG(Args&&... args);
public:
    Chat_Server(uint16_t net_port, int thd_cnt) : pool(thd_cnt), port(net_port) {}
    void start_server();
};