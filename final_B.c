#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <winsock2.h>

#pragma comment(lib, "ws2_32.lib")

#define PORT 8000
#define BUFFER_SIZE 4096
#define CSV_FILE "F:\\M12\\N\\weather_data.csv"

void init_csv();
int get_latest_record(char *time_buf, char *temp_buf, char *humid_buf);
void send_response(SOCKET client, const char *status, const char *content_type, const char *body);
void handle_get_home(SOCKET client);
void handle_post_weather(SOCKET client, char *request);
void trim(char *s);
int receive_request(SOCKET client, char *buffer, int buffer_size);

int main() {
    WSADATA wsa;
    SOCKET server_socket, client_socket;
    struct sockaddr_in server_addr, client_addr;
    int client_len = sizeof(client_addr);

    init_csv();

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("WSAStartup failed.\n");
        return 1;
    }

    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET) {
        printf("Socket creation failed.\n");
        WSACleanup();
        return 1;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        printf("Bind failed. Maybe port %d is already used.\n", PORT);
        closesocket(server_socket);
        WSACleanup();
        return 1;
    }

    listen(server_socket, 5);

    printf("Weather Server is running on port %d...\n", PORT);
    printf("Open browser: http://localhost:%d/\n", PORT);

    while (1) {
        char buffer[BUFFER_SIZE];
        client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);
        if (client_socket == INVALID_SOCKET) continue;

        memset(buffer, 0, sizeof(buffer));

        if (!receive_request(client_socket, buffer, sizeof(buffer))) {
            closesocket(client_socket);
            continue;
        }

        printf("\n===== New Request =====\n%s\n", buffer);
        fflush(stdout);

        if (strncmp(buffer, "GET / ", 6) == 0 || strncmp(buffer, "GET /HTTP", 9) == 0) {
            handle_get_home(client_socket);
        } else if (strncmp(buffer, "POST /weather", 13) == 0) {
            handle_post_weather(client_socket, buffer);
        } else {
            send_response(client_socket, "404 Not Found", "text/plain", "Not Found");
        }
        closesocket(client_socket);
    }

    closesocket(server_socket);
    WSACleanup();
    return 0;
}

void init_csv() {
    FILE *fp = fopen(CSV_FILE, "r");
    if (fp == NULL) {
        fp = fopen(CSV_FILE, "w");
        if (fp != NULL) {
            fprintf(fp, "received_datetime,temperature,humidity\n");
            fclose(fp);
        }
    } else {
        fclose(fp);
    }
}

int get_latest_record(char *time_buf, char *temp_buf, char *humid_buf) {
    FILE *fp = fopen(CSV_FILE, "r");
    char line[256];
    char last_line[256] = "";

    if (fp == NULL) return 0;

    fgets(line, sizeof(line), fp);
    while (fgets(line, sizeof(line), fp) != NULL) {
        strcpy(last_line, line);
    }
    fclose(fp);

    if (strlen(last_line) == 0) return 0;

    trim(last_line);
    char *p1 = strtok(last_line, ",");
    char *p2 = strtok(NULL, ",");
    char *p3 = strtok(NULL, ",");

    if (p1 == NULL || p2 == NULL || p3 == NULL) return 0;

    strcpy(time_buf, p1);
    strcpy(temp_buf, p2);
    strcpy(humid_buf, p3);
    return 1;
}

void handle_get_home(SOCKET client) {
    char latest_time[64] = "";
    char latest_temp[32] = "";
    char latest_humid[32] = "";
    char body[1024];

    if (get_latest_record(latest_time, latest_temp, latest_humid)) {
        snprintf(body, sizeof(body),
                 "<h1>Weather Server</h1>"
                 "<p><b>Latest Time:</b> %s</p>"
                 "<p><b>Latest Temperature:</b> %s C</p>"
                 "<p><b>Latest Humidity:</b> %s %%</p>",
                 latest_time, latest_temp, latest_humid);
    } else {
        snprintf(body, sizeof(body), "<h1>Weather Server</h1><p>No data received yet.</p>");
    }
    send_response(client, "200 OK", "text/html", body);
}

void handle_post_weather(SOCKET client, char *request) {
    char *body;
    char data[128], temp[32], humid[32];
    char latest_time[64], latest_temp[32], latest_humid[32];

    body = strstr(request, "\r\n\r\n");
    if (body == NULL) {
        send_response(client, "400 Bad Request", "text/plain", "Bad Request");
        return;
    }
    body += 4;

    strncpy(data, body, sizeof(data) - 1);
    data[sizeof(data) - 1] = '\0';
    trim(data);

    printf("Received: %s\n", data);

    char *p = strchr(data, ',');
    if (p == NULL) {
        send_response(client, "400 Bad Request", "text/plain", "Bad data format");
        return;
    }
    *p = '\0';

    strcpy(temp, data);
    strcpy(humid, p + 1);
    trim(temp); 
    trim(humid);

    if (get_latest_record(latest_time, latest_temp, latest_humid)) {
        if (strcmp(latest_temp, temp) == 0 && strcmp(latest_humid, humid) == 0) {
            printf("Same data. Not saved.\n");
            send_response(client, "200 OK", "text/plain", "Same data. Not saved.");
            return;
        }
    }

    time_t now = time(NULL);
    struct tm *local_time = localtime(&now);
    char time_text[64];
    strftime(time_text, sizeof(time_text), "%Y-%m-%d %H:%M:%S", local_time);

    FILE *fp = fopen(CSV_FILE, "a");
    if (fp == NULL) {
        send_response(client, "500 Internal Server Error", "text/plain", "Cannot open CSV file");
        return;
    }

    fprintf(fp, "%s,%s,%s\n", time_text, temp, humid);
    fclose(fp);

    printf("Saved: %s, %s, %s\n", time_text, temp, humid);
    send_response(client, "200 OK", "text/plain", "Saved");
}

void send_response(SOCKET client, const char *status, const char *content_type, const char *body) {
    char response[2048];
    snprintf(response, sizeof(response),
             "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %d\r\nConnection: close\r\n\r\n%s",
             status, content_type, (int)strlen(body), body);
    send(client, response, strlen(response), 0);
}

int receive_request(SOCKET client, char *buffer, int buffer_size) {
    int total = 0;
    int content_length = 0;
    char *header_end = NULL;

    while (total < buffer_size - 1) {
        int n = recv(client, buffer + total, buffer_size - 1 - total, 0);
        if (n <= 0) break;

        total += n;
        buffer[total] = '\0';
        header_end = strstr(buffer, "\r\n\r\n");

        if (header_end != NULL) {
            char *cl = strstr(buffer, "Content-Length:");
            if (cl != NULL) sscanf(cl, "Content-Length: %d", &content_length);

            int header_len = (int)(header_end - buffer) + 4;
            int body_len = total - header_len;

            if (body_len >= content_length) return 1;
        }
    }
    return total > 0;
}

void trim(char *s) {
    int len = strlen(s);
    while (len > 0 && (s[len - 1] == '\r' || s[len - 1] == '\n' || s[len - 1] == ' ')) {
        s[--len] = '\0';
    }

    int start = 0;
    while (s[start] == '\r' || s[start] == '\n' || s[start] == ' ') start++;

    if (start > 0) {
        int i = 0;
        while (s[start] != '\0') s[i++] = s[start++];
        s[i] = '\0';
    }
}