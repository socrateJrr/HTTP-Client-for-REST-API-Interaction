#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "requests.h"

#define BUFSIZ 8192
#define LINELEN 1024

void compute_message(char *message, const char *line)
{
    strcat(message, line);
    strcat(message, "\r\n");
}

int open_connection(const char *ip, int port)
{
    int sockfd;
    struct sockaddr_in serv_addr;

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0)
        return -1;

    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);
    inet_pton(AF_INET, ip, &serv_addr.sin_addr);

    if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0)
    {
        close(sockfd);
        return -1;
    }
    return sockfd;
}

void send_to_server(int sockfd, const char *message)
{
    send(sockfd, message, strlen(message), 0);
}

char *receive_from_server(int sockfd)
{
    char *response = malloc(BUFSIZ);
    int total_received = 0, bytes_received;

    while ((bytes_received = recv(sockfd, response + total_received, BUFSIZ - total_received - 1, 0)) > 0)
    {
        total_received += bytes_received;

        if (strstr(response, "\r\n\r\n"))
        {
            char *content_len = strstr(response, "Content-Length: ");
            if (content_len)
            {
                int len = atoi(content_len + 16);
                char *body = strstr(response, "\r\n\r\n") + 4;
                if ((body - response) + len <= total_received)
                    break;
            }
            else
                break;
        }

        // in caz ca mai avem nevoie
        if (total_received >= BUFSIZ - 1)
            response = realloc(response, total_received + BUFSIZ);
    }

    response[total_received] = '\0';
    return response;
}

char *compute_get_request(const char *host, const char *url, const char *par,
                          const char *cookie, const char *token)
{
    char *message = malloc(BUFSIZ * sizeof(char));
    memset(message, 0, BUFSIZ * sizeof(char));
    char *line = malloc(LINELEN * sizeof(char));
    memset(line, 0, LINELEN * sizeof(char));

    // construim prima linie
    sprintf(line, "GET %s HTTP/1.1", url);
    compute_message(message, line);

    // host
    sprintf(line, "Host: %s", host);
    compute_message(message, line);

    // vedem daca existaa cookie
    if (cookie)
    {
        sprintf(line, "Cookie: %s", cookie);
        compute_message(message, line);
    }

    // vedem daca exista token
    if (token)
    {
        sprintf(line, "Authorization: Bearer %s", token);
        compute_message(message, line);
    }

    compute_message(message, "");
    free(line);
    return message;
}

char *compute_post_request(const char *host, const char *url, const char *content_type,
                           const char *body_data, const char *cookie, const char *token)
{
    char *message = malloc(BUFSIZ);
    memset(message, 0, BUFSIZ);

    // construim prima linie
    sprintf(message, "POST %s HTTP/1.1\r\n", url);

    // aici aveam headers
    sprintf(message + strlen(message), "Host: %s\r\n", host);
    sprintf(message + strlen(message), "Content-Type: %s\r\n", content_type);
    sprintf(message + strlen(message), "Content-Length: %zu\r\n", strlen(body_data));

    if (cookie)
        sprintf(message + strlen(message), "Cookie: %s\r\n", cookie);
    if (token)
        sprintf(message + strlen(message), "Authorization: Bearer %s\r\n", token);

    strcat(message, "\r\n");
    strcat(message, body_data);
    return message;
}

char *compute_delete_request(const char *host, const char *url,
                             const char *cookie, const char *token)
{
    char *message = malloc(BUFSIZ * sizeof(char));
    memset(message, 0, BUFSIZ * sizeof(char));
    char *line = malloc(LINELEN * sizeof(char));
    memset(line, 0, LINELEN * sizeof(char));

    sprintf(line, "DELETE %s HTTP/1.1", url);
    compute_message(message, line);

    sprintf(line, "Host: %s", host);
    compute_message(message, line);

    if (cookie)
    {
        sprintf(line, "Cookie: %s", cookie);
        compute_message(message, line);
    }

    if (token)
    {
        sprintf(line, "Authorization: Bearer %s", token);
        compute_message(message, line);
    }

    compute_message(message, "");
    free(line);
    return message;
}

char *compute_put_request(const char *host, const char *url, const char *content_type,
                          const char *body_data, const char *cookie, const char *token)
{
    char *message = malloc(BUFSIZ * sizeof(char));
    memset(message, 0, BUFSIZ * sizeof(char));
    char *line = malloc(LINELEN * sizeof(char));
    memset(line, 0, LINELEN * sizeof(char));

    snprintf(line, LINELEN, "PUT %s HTTP/1.1", url);
    compute_message(message, line);

    snprintf(line, LINELEN, "Host: %s", host);
    compute_message(message, line);

    if (cookie)
    {
        snprintf(line, LINELEN, "Cookie: %s", cookie);
        compute_message(message, line);
    }

    if (token)
    {
        snprintf(line, LINELEN, "Authorization: Bearer %s", token);
        compute_message(message, line);
    }

    snprintf(line, LINELEN, "Content-Type: %s", content_type);
    compute_message(message, line);

    snprintf(line, LINELEN, "Content-Length: %ld", strlen(body_data));
    compute_message(message, line);

    compute_message(message, "");
    compute_message(message, body_data);
    free(line);
    return message;
}