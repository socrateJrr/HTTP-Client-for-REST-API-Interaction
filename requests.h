#ifndef REQUESTS_H
#define REQUESTS_H

#define SERVER_IP "63.32.125.183"
#define SERVER_PORT 8081

void compute_message(char *message, const char *line);
int open_connection(const char *ip, int port);
void send_to_server(int sockfd, const char *message);
char *receive_from_server(int sockfd);
char *compute_get_request(const char *host, const char *url, const char *query_params,
                          const char *cookie, const char *token);
char *compute_post_request(const char *host, const char *url, const char *content_type,
                           const char *body_data, const char *cookie, const char *token);
char *compute_delete_request(const char *host, const char *url, const char *cookie, const char *token);
char *compute_put_request(const char *host, const char *url, const char *content_type,
                          const char *body_data, const char *cookie, const char *token);
#endif