#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include "config.h"
#include "hash_table.h"
#include <winsock2.h>
#include <ws2tcpip.h>

typedef struct {
    SOCKET listen_socket;
    HANDLE thread_handle;
    volatile BOOL running;
    HashTable* usage_table;
    int port;
} HttpServer;

BOOL http_server_start(HttpServer* server, HashTable* usage_table, int port);
void http_server_stop(HttpServer* server);

#endif
