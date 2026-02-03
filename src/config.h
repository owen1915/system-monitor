#ifndef CONFIG_H
#define CONFIG_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

/* Monitoring settings */
#define POLL_INTERVAL_MS        200
#define SAVE_INTERVAL_MS        10000

/* HTTP server settings */
#define HTTP_PORT               8080
#define HTTP_BUFFER_SIZE        8192
#define HTTP_TIMEOUT_MS         5000
#define HTTP_BACKLOG            5

/* Data structure settings */
#define HASH_TABLE_SIZE         256
#define MAX_APPS                1000
#define MAX_JSON_SIZE           (1024 * 1024)

/* File paths */
#define USAGE_FILE_PATH         "data\\usage.json"
#define USAGE_FILE_TEMP         "data\\usage.json.tmp"
#define WEB_ROOT_PATH           "web"

/* JSON format version */
#define JSON_VERSION            1

#endif
