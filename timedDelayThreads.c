// Author: Kuldip Sahota
// N01695125

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#define sleep(x) Sleep(1000 * (x))
typedef SOCKET socket_t;
#else
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
typedef int socket_t;
#endif

#define PORT 8080

// Struct to safely pass socket and client ID to threads
typedef struct {
    socket_t sock;
    int id;
} thread_info_t;

// Client handler
void handle_client(socket_t client_socket, int client_id) {
    char *message = "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 13\r\nConnection: close\r\n\r\nHello Client!";
    
    printf("[Server] Handling client %d...\n", client_id);
    printf("[Server] Processing request for 5 seconds...\n");
    sleep(5);
    
    send(client_socket, message, (int)strlen(message), 0);
    printf("[Server] Response sent to client %d. Closing connection.\n", client_id);
    
#ifdef _WIN32
    closesocket(client_socket);
#else
    close(client_socket);
#endif
}

#ifdef _WIN32
// Thread wrapper for Windows
DWORD WINAPI thread_func(LPVOID arg) {
    thread_info_t* info = (thread_info_t*)arg;
    handle_client(info->sock, info->id);
    free(info);
    return 0;
}
#else
// Thread wrapper for POSIX
void* thread_func(void* arg) {
    thread_info_t* info = (thread_info_t*)arg;
    handle_client(info->sock, info->id);
    free(info);
    return NULL;
}
#endif

int main() {
#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2,2), &wsaData);
#endif

    socket_t server_socket, client_socket;
    struct sockaddr_in server_addr, client_addr;
    int addr_len = sizeof(client_addr);
    int client_count = 0;

    // Create server socket
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr));
    listen(server_socket, 5);

    printf("Server listening on port %d...\n", PORT);
    printf("NOTE: This server is MULTITHREADED. It can handle multiple clients in parallel!\n\n");

    while (1) {
        client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &addr_len);
        if (client_socket != INVALID_SOCKET) {
            client_count++;

            // Allocate and populate thread info
            thread_info_t* info = malloc(sizeof(thread_info_t));
            info->sock = client_socket;
            info->id = client_count;

#ifdef _WIN32
            HANDLE thread = CreateThread(NULL, 0, thread_func, info, 0, NULL);
            CloseHandle(thread);  // Detach
#else
            pthread_t thread;
            pthread_create(&thread, NULL, thread_func, info);
            pthread_detach(thread);  // Automatically cleans up
#endif
        }
    }

#ifdef _WIN32
    closesocket(server_socket);
    WSACleanup();
#else
    close(server_socket);
#endif
    return 0;
}