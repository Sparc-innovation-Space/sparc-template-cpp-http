// A minimal HTTP server in C++20 for SPARC Cloud: /healthz for the platform, / for a page.
// Standard C++ and POSIX sockets only. One connection at a time, which is enough to start.
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <string_view>

namespace {

constexpr std::string_view kPage =
    "<!doctype html><html lang=\"en\"><head><meta charset=\"utf-8\"><title>C++ on SPARC Cloud</title></head>"
    "<body><h1>Hello from C++</h1><p>Edit server.cpp, commit, and push to deploy.</p></body></html>";

void respond(int fd, std::string_view status, std::string_view type, std::string_view body) {
    std::string head = "HTTP/1.1 " + std::string(status) + "\r\nContent-Type: " + std::string(type) +
                       "\r\nContent-Length: " + std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n";
    (void)write(fd, head.data(), head.size());
    (void)write(fd, body.data(), body.size());
}

void handle(int fd) {
    char buf[2048];
    const ssize_t got = read(fd, buf, sizeof buf - 1);
    if (got <= 0) return;
    const std::string_view request(buf, static_cast<std::size_t>(got));
    if (request.starts_with("GET /healthz ")) {
        respond(fd, "200 OK", "text/plain; charset=utf-8", "ok\n");
    } else if (request.starts_with("GET / ")) {
        respond(fd, "200 OK", "text/html; charset=utf-8", kPage);
    } else {
        respond(fd, "404 Not Found", "text/plain; charset=utf-8", "not found\n");
    }
}

}  // namespace

int main() {
    const char* port_text = std::getenv("PORT");
    const auto port = static_cast<unsigned short>(port_text ? std::atoi(port_text) : 8080);

    const int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) { std::perror("socket"); return 1; }
    const int on = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);
    if (bind(server, reinterpret_cast<sockaddr*>(&addr), sizeof addr) < 0) { std::perror("bind"); return 1; }
    if (listen(server, 16) < 0) { std::perror("listen"); return 1; }
    std::cerr << "listening on port " << port << '\n';

    for (;;) {
        const int fd = accept(server, nullptr, nullptr);
        if (fd < 0) continue;
        handle(fd);
        close(fd);
    }
}
