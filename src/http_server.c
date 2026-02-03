#include "http_server.h"
#include "storage.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>

#pragma comment(lib, "ws2_32.lib")

static const char* get_content_type(const char* path) {
    const char* ext = strrchr(path, '.');
    if (!ext) return "application/octet-stream";
    if (_stricmp(ext, ".html") == 0) return "text/html";
    if (_stricmp(ext, ".css") == 0) return "text/css";
    if (_stricmp(ext, ".js") == 0) return "application/javascript";
    if (_stricmp(ext, ".json") == 0) return "application/json";
    return "application/octet-stream";
}

static void send_response(SOCKET client, int status, const char* content_type,
                          const char* body, size_t body_len) {
    const char* status_text = (status == 200) ? "OK" :
                              (status == 404) ? "Not Found" :
                              (status == 500) ? "Internal Server Error" : "Unknown";

    char header[512];
    int header_len = snprintf(header, sizeof(header),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Connection: close\r\n"
        "\r\n",
        status, status_text, content_type, body_len);

    send(client, header, header_len, 0);
    if (body && body_len > 0) {
        send(client, body, (int)body_len, 0);
    }
}

static void send_404(SOCKET client) {
    const char* body = "404 Not Found";
    send_response(client, 404, "text/plain", body, strlen(body));
}

static void serve_static_file(SOCKET client, const char* path) {
    char filepath[MAX_PATH];
    snprintf(filepath, sizeof(filepath), "%s%s", WEB_ROOT_PATH, path);

    for (char* p = filepath; *p; p++) {
        if (*p == '/') *p = '\\';
    }

    DWORD size;
    char* content = read_file(filepath, &size);
    if (!content) {
        send_404(client);
        return;
    }

    send_response(client, 200, get_content_type(filepath), content, size);
    free(content);
}

static void serve_api_usage(SOCKET client, HashTable* ht) {
    char* json = storage_to_json(ht);
    if (!json) {
        const char* error = "{\"error\":\"Failed to generate JSON\"}";
        send_response(client, 500, "application/json", error, strlen(error));
        return;
    }

    send_response(client, 200, "application/json", json, strlen(json));
    free(json);
}

static void handle_request(HttpServer* server, SOCKET client) {
    char buffer[HTTP_BUFFER_SIZE];
    int received = recv(client, buffer, sizeof(buffer) - 1, 0);
    if (received <= 0) {
        return;
    }
    buffer[received] = '\0';

    char method[16] = {0};
    char path[256] = {0};
    sscanf(buffer, "%15s %255s", method, path);

    if (_stricmp(method, "GET") != 0) {
        const char* body = "Method Not Allowed";
        send_response(client, 405, "text/plain", body, strlen(body));
        return;
    }

    if (strcmp(path, "/") == 0) {
        serve_static_file(client, "/index.html");
    } else if (strcmp(path, "/api/usage") == 0) {
        serve_api_usage(client, server->usage_table);
    } else if (strncmp(path, "/api/", 5) == 0) {
        send_404(client);
    } else {
        serve_static_file(client, path);
    }
}

static DWORD WINAPI http_server_thread(LPVOID param) {
    HttpServer* server = (HttpServer*)param;
    fd_set read_fds;
    struct timeval timeout;

    while (server->running) {
        FD_ZERO(&read_fds);
        FD_SET(server->listen_socket, &read_fds);

        timeout.tv_sec = 1;
        timeout.tv_usec = 0;

        int result = select(0, &read_fds, NULL, NULL, &timeout);
        if (result > 0 && FD_ISSET(server->listen_socket, &read_fds)) {
            SOCKET client = accept(server->listen_socket, NULL, NULL);
            if (client != INVALID_SOCKET) {
                handle_request(server, client);
                closesocket(client);
            }
        }
    }

    return 0;
}

BOOL http_server_start(HttpServer* server, HashTable* usage_table, int port) {
    WSADATA wsa_data;
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
        printf("WSAStartup failed\n");
        return FALSE;
    }

    server->listen_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server->listen_socket == INVALID_SOCKET) {
        printf("Socket creation failed\n");
        WSACleanup();
        return FALSE;
    }

    int opt = 1;
    setsockopt(server->listen_socket, SOL_SOCKET, SO_REUSEADDR,
               (const char*)&opt, sizeof(opt));

    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    addr.sin_port = htons((u_short)port);

    if (bind(server->listen_socket, (struct sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        printf("Bind failed on port %d\n", port);
        closesocket(server->listen_socket);
        WSACleanup();
        return FALSE;
    }

    if (listen(server->listen_socket, HTTP_BACKLOG) == SOCKET_ERROR) {
        printf("Listen failed\n");
        closesocket(server->listen_socket);
        WSACleanup();
        return FALSE;
    }

    server->usage_table = usage_table;
    server->port = port;
    server->running = TRUE;

    server->thread_handle = CreateThread(NULL, 0, http_server_thread, server, 0, NULL);
    if (!server->thread_handle) {
        printf("Failed to create server thread\n");
        closesocket(server->listen_socket);
        WSACleanup();
        return FALSE;
    }

    return TRUE;
}

void http_server_stop(HttpServer* server) {
    server->running = FALSE;

    if (server->listen_socket != INVALID_SOCKET) {
        closesocket(server->listen_socket);
        server->listen_socket = INVALID_SOCKET;
    }

    if (server->thread_handle) {
        WaitForSingleObject(server->thread_handle, 5000);
        CloseHandle(server->thread_handle);
        server->thread_handle = NULL;
    }

    WSACleanup();
}
