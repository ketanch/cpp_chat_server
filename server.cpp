#include "chat_server.h"

int main() {
    Chat_Server cs(8080, 4);
    cs.start_server();
    return 0;
}