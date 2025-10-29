#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "utils.h"
#include "requests.h"
#include "parson.h"

char *cookie = NULL;
char *jwt_token = NULL;
char *current_username = NULL;

void big_free()
{
    if (cookie)
        free(cookie);
    if (jwt_token)
        free(jwt_token);
    cookie = NULL;
    jwt_token = NULL;
}

int extract_hVal(const char *response, const char *header_name, char **dest)
{
    char *start = strstr(response, header_name);
    if (!start)
        return 0;

    start += strlen(header_name);
    char *end = strchr(start, '\r');
    if (!end)
        return 0;

    free(*dest);
    *dest = malloc(end - start + 1);
    if (!*dest)
        return 0;

    strncpy(*dest, start, end - start);
    (*dest)[end - start] = '\0';
    return 1;
}

void handle_login_admin()
{
    char username[256], password[256];

    printf("username=");
    fgets(username, sizeof(username), stdin);
    char *newline_ptr = strchr(username, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    printf("password=");
    fgets(password, sizeof(password), stdin);
    newline_ptr = strchr(password, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    // cream payload ul JSON
    JSON_Value *root_value = json_value_init_object();
    JSON_Object *root_object = json_value_get_object(root_value);
    json_object_set_string(root_object, "username", username);
    json_object_set_string(root_object, "password", password);

    char *serial_string = json_serialize_to_string(root_value);

    int sockfd = open_connection(SERVER_IP, SERVER_PORT);
    char *request = compute_post_request(SERVER_IP, "/api/v1/tema/admin/login",
                                         "application/json", serial_string, NULL, NULL);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    // aici ne uita la raspunsul de la server
    if (strstr(response, "200 OK"))
    {
        // extragem cookie ul
        extract_hVal(response, "Set-Cookie: ", &cookie);
        printf("SUCCESS: Admin autentificat cu succes\n");
    }
    else
        printf("ERROR: Autentificare esuata\n");

    json_value_free(root_value);
    json_free_serialized_string(serial_string);
    free(response);
    free(request);
    close(sockfd);
}

void handle_add_user()
{
    if (!cookie)
    {
        printf("ERROR: Nu este logat adminul\n");
        return;
    }

    char username[256], password[256];

    printf("username=");
    fgets(username, sizeof(username), stdin);
    char *newline_ptr = strchr(username, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    printf("password=");
    fgets(password, sizeof(password), stdin);
    newline_ptr = strchr(password, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    JSON_Value *root_value = json_value_init_object();
    JSON_Object *root_object = json_value_get_object(root_value);
    json_object_set_string(root_object, "username", username);
    json_object_set_string(root_object, "password", password);

    char *serial_string = json_serialize_to_string(root_value);

    int sockfd = open_connection(SERVER_IP, SERVER_PORT);
    char *request = compute_post_request(SERVER_IP, "/api/v1/tema/admin/users",
                                         "application/json", serial_string, cookie, NULL);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK") || strstr(response, "201 CREATED"))
        printf("SUCCESS: Utilizator adaugat cu succes\n");
    else
        printf("ERROR: Adaugarea utilizatorului esuata\n");

    free(request);
    free(response);
    json_value_free(root_value);
    json_free_serialized_string(serial_string);
    close(sockfd);
}

void handle_get_users()
{
    if (!cookie)
    {
        printf("ERROR: Nu este logat adminul\n");
        return;
    }

    int sockfd = open_connection(SERVER_IP, SERVER_PORT);
    char *request = compute_get_request(SERVER_IP, "/api/v1/tema/admin/users", NULL, cookie, NULL);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    // ne uitam dupa json body
    char *json_start = strstr(response, "\r\n\r\n");
    if (json_start)
    {
        json_start += 4;
        JSON_Value *root_value = json_parse_string(json_start);
        if (root_value)
        {
            JSON_Object *root_object = json_value_get_object(root_value);
            JSON_Array *users = json_object_get_array(root_object, "users");
            if (users)
            {
                printf("SUCCESS: Lista utilizatorilor\n");
                for (size_t i = 0; i < json_array_get_count(users); i++)
                {
                    JSON_Object *user = json_array_get_object(users, i);
                    const char *username = json_object_get_string(user, "username");
                    const char *password = json_object_get_string(user, "password");
                    printf("#%zu %s:%s\n", i + 1, username, password);
                }
            }
            else
                printf("ERROR: Raspuns invalid\n");
        }
        else
            printf("ERROR: Raspuns invalid\n");
    }
    else
        printf("ERROR: Raspuns invalid\n");

    free(request);
    free(response);
    close(sockfd);
}

void handle_delete_user()
{
    if (!cookie)
    {
        printf("ERROR: Nu este logat adminul\n");
        return;
    }

    char username[256];

    printf("username=");
    fgets(username, sizeof(username), stdin);
    char *newline_ptr = strchr(username, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    int sockfd = open_connection(SERVER_IP, SERVER_PORT);

    char url[512];
    strcpy(url, "/api/v1/tema/admin/users/");
    strcat(url, username);
    char *request = compute_delete_request(SERVER_IP, url, cookie, NULL);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK"))
        printf("SUCCESS: Utilizator sters\n");
    else
        printf("ERROR: Utilizator nesters\n");

    free(request);
    free(response);
    close(sockfd);
}

void handle_login()
{
    char admin_username[256], username[256], password[256];

    printf("admin_username=");
    fgets(admin_username, sizeof(admin_username), stdin);
    char *newline_ptr = strchr(admin_username, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    printf("username=");
    fgets(username, sizeof(username), stdin);
    newline_ptr = strchr(username, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    printf("password=");
    fgets(password, sizeof(password), stdin);
    newline_ptr = strchr(password, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    JSON_Value *root_value = json_value_init_object();
    JSON_Object *root_object = json_value_get_object(root_value);
    json_object_set_string(root_object, "admin_username", admin_username);
    json_object_set_string(root_object, "username", username);
    json_object_set_string(root_object, "password", password);

    char *serial_string = json_serialize_to_string(root_value);
    int sockfd = open_connection(SERVER_IP, SERVER_PORT);
    char *request = compute_post_request(SERVER_IP, "/api/v1/tema/user/login",
                                         "application/json", serial_string, NULL, NULL);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK"))
    {
        free(current_username);
        current_username = malloc(strlen(username) + 1);
        if (current_username)
            strcpy(current_username, username);

        // scoatem token ul si cookie ul
        extract_hVal(response, "Authorization: Bearer ", &jwt_token);
        extract_hVal(response, "Set-Cookie: ", &cookie);
        printf("SUCCESS: Autentificare reusita\n");
    }
    else
        printf("ERROR: Autentificare esuata\n");

    free(request);
    free(response);
    json_value_free(root_value);
    json_free_serialized_string(serial_string);
    close(sockfd);
}

void handle_get_access()
{
    if (!cookie)
    {
        printf("ERROR: Nu esti logat\n");
        return;
    }

    int sockfd = open_connection(SERVER_IP, SERVER_PORT);
    char *request = compute_get_request(SERVER_IP, "/api/v1/tema/library/access", NULL, cookie, NULL);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK"))
    {
        char *token_start = strstr(response, "\"token\":\"");
        if (token_start)
        {
            token_start += strlen("\"token\":\"");
            char *token_end = strchr(token_start, '"');
            if (token_end)
            {
                free(jwt_token);
                jwt_token = malloc(token_end - token_start + 1);
                if (jwt_token)
                {
                    strncpy(jwt_token, token_start, token_end - token_start);
                    jwt_token[token_end - token_start] = '\0';
                }
                printf("SUCCESS: Token JWT primit\n");
            }
        }
        else
            printf("ERROR: Nu s-a primit token\n");
    }
    else
        printf("ERROR: Acces refuzat\n");

    free(request);
    free(response);
    close(sockfd);
}

void handle_get_movies()
{
    if (!jwt_token)
    {
        printf("ERROR: TRebuie sa ai acces inainte\n");
        return;
    }

    int sockfd = open_connection(SERVER_IP, SERVER_PORT);
    char *request = compute_get_request(SERVER_IP, "/api/v1/tema/library/movies",
                                        NULL, cookie, jwt_token);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    char *json_start = strstr(response, "\r\n\r\n");
    if (json_start)
    {
        json_start += 4;
        JSON_Value *val = json_parse_string(json_start);
        if (val)
        {
            JSON_Object *root_obj = json_value_get_object(val);
            if (root_obj)
            {
                JSON_Array *movies = json_object_get_array(root_obj, "movies");
                if (movies)
                {
                    // Parcurgem filmele si le afisam
                    printf("SUCCESS: Lista filmelor\n");
                    for (int i = json_array_get_count(movies) - 1; i >= 0; i--)
                    {
                        JSON_Object *movie = json_array_get_object(movies, i);
                        const char *title = json_object_get_string(movie, "title");
                        int id = (int)json_object_get_number(movie, "id");
                        printf("#%d %s\n", id, title);
                    }
                }
            }
        }
    }

    free(request);
    free(response);
    close(sockfd);
}

void handle_get_movie()
{
    if (!jwt_token)
    {
        printf("ERROR: TRebuie sa ai acces inainte\n");
        return;
    }

    char id[16];
    printf("id= ");
    fgets(id, sizeof(id), stdin);
    char *newline_ptr = strchr(id, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    char url[256];
    strcpy(url, "/api/v1/tema/library/movies/");
    strcat(url, id);

    int sockfd = open_connection(SERVER_IP, SERVER_PORT);
    char *request = compute_get_request(SERVER_IP, url, NULL, NULL, jwt_token);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    char *json_start = strstr(response, "\r\n\r\n");
    if (json_start)
    {
        json_start += 4;
        puts(json_start);
    }
    else
        printf("ERROR: Raspuns invalid\n");

    free(request);
    free(response);
    close(sockfd);
}

void handle_add_movie()
{
    if (!jwt_token)
    {
        printf("ERROR: Trebuie sa ai acces ianinte\n");
        return;
    }

    char title[256], year[10], description[512], rating[10];

    printf("title= ");
    fgets(title, sizeof(title), stdin);
    char *newline_ptr = strchr(title, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    printf("year= ");
    fgets(year, sizeof(year), stdin);
    newline_ptr = strchr(year, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    printf("description= ");
    fgets(description, sizeof(description), stdin);
    newline_ptr = strchr(description, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    printf("rating= ");
    fgets(rating, sizeof(rating), stdin);
    newline_ptr = strchr(rating, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    JSON_Value *val = json_value_init_object();
    JSON_Object *obj = json_value_get_object(val);
    json_object_set_string(obj, "title", title);
    json_object_set_number(obj, "year", atoi(year));
    json_object_set_string(obj, "description", description);
    json_object_set_number(obj, "rating", atof(rating));

    char *body = json_serialize_to_string(val);
    int sockfd = open_connection(SERVER_IP, SERVER_PORT);
    char *request = compute_post_request(SERVER_IP, "/api/v1/tema/library/movies",
                                         "application/json", body, NULL, jwt_token);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK") || strstr(response, "201 CREATED"))
        printf("SUCCESS: Film adaugat\n");
    else
        printf("ERROR: Adaugare esuata\n");

    free(request);
    free(response);
    json_value_free(val);
    json_free_serialized_string(body);
    close(sockfd);
}

void handle_delete_movie()
{
    if (!jwt_token)
    {
        printf("ERROR: Trebuie sa ai acces inainte\n");
        return;
    }

    char id[16];
    printf("id= ");
    fgets(id, sizeof(id), stdin);
    char *newline_ptr = strchr(id, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    char url[256];
    strcpy(url, "/api/v1/tema/library/movies/");
    strcat(url, id);

    int sockfd = open_connection(SERVER_IP, SERVER_PORT);
    char *request = compute_delete_request(SERVER_IP, url, NULL, jwt_token);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK"))
        printf("SUCCESS: Film sters cu succes\n");
    else
        printf("ERROR: Stergere esuata\n");

    free(request);
    free(response);
    close(sockfd);
}

void handle_update_movie()
{
    if (!jwt_token)
    {
        printf("ERROR: Trebuie sa ai acces inainte\n");
        return;
    }

    char id[16], title[256], year[10], description[512], rating[10];

    printf("id=");
    fgets(id, sizeof(id), stdin);
    char *newline_ptr = strchr(id, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    printf("title=");
    fgets(title, sizeof(title), stdin);
    newline_ptr = strchr(title, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    printf("year=");
    fgets(year, sizeof(year), stdin);
    newline_ptr = strchr(year, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    printf("description=");
    fgets(description, sizeof(description), stdin);
    newline_ptr = strchr(description, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    printf("rating=");
    fgets(rating, sizeof(rating), stdin);
    newline_ptr = strchr(rating, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    // INputul asta trebuie sa fie numar
    if (!is_valid_number(year) || !is_valid_number(rating))
    {
        printf("ERROR: Year si rating trebuie sa fie numere\n");
        return;
    }

    JSON_Value *val = json_value_init_object();
    JSON_Object *obj = json_value_get_object(val);
    json_object_set_string(obj, "title", title);
    json_object_set_number(obj, "year", atoi(year));
    json_object_set_string(obj, "description", description);
    json_object_set_number(obj, "rating", atof(rating));

    char *body = json_serialize_to_string(val);

    char url[256];
    strcpy(url, "/api/v1/tema/library/movies/");
    strcat(url, id);

    int sockfd = open_connection(SERVER_IP, SERVER_PORT);
    char *request = compute_put_request(SERVER_IP, url,
                                        "application/json", body, NULL, jwt_token);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK"))
        printf("SUCCESS: Film actualizat\n");
    else
    {
        printf("ERROR: Update esuat\n");
        char *response_body = strstr(response, "\r\n\r\n");
        if (response_body)
            printf("Server response: %s\n", response_body + 4);
    }

    free(request);
    free(response);
    json_value_free(val);
    json_free_serialized_string(body);
    close(sockfd);
}

void handle_logout_admin()
{
    if (!cookie)
    {
        printf("ERROR: NU este adminul logat\n");
        return;
    }

    int sockfd = open_connection(SERVER_IP, SERVER_PORT);
    char *request = compute_get_request(SERVER_IP, "/api/v1/tema/admin/logout", NULL, cookie, NULL);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK"))
    {
        cookie = NULL;
        printf("SUCCESS: Admin delogat\n");
    }
    else
        printf("ERROR: Delogare esuata\n");

    free(request);
    free(response);
    close(sockfd);
}

void handle_logout()
{
    if (!cookie)
    {
        printf("ERROR: Nu esti logat\n");
        return;
    }

    int sockfd = open_connection(SERVER_IP, SERVER_PORT);
    char *request = compute_get_request(SERVER_IP, "/api/v1/tema/user/logout", NULL, cookie, NULL);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK"))
    {
        jwt_token = NULL;
        cookie = NULL;
        printf("SUCCESS: Utilizator delogat\n");
    }
    else
        printf("ERROR: Delogare esuata\n");

    free(request);
    free(response);
    close(sockfd);
}

void handle_get_collections()
{
    if (!jwt_token)
    {
        printf("ERROR: Trebuie sa ai acces inainte\n");
        return;
    }

    int sockfd = open_connection(SERVER_IP, SERVER_PORT);
    char *request = compute_get_request(SERVER_IP, "/api/v1/tema/library/collections", NULL, cookie, jwt_token);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    char *json_start = strstr(response, "\r\n\r\n");
    if (json_start)
    {
        json_start += 4;
        JSON_Value *val = json_parse_string(json_start);
        if (val)
        {
            JSON_Object *obj = json_value_get_object(val);
            JSON_Array *collections = json_object_get_array(obj, "collections");
            if (collections && json_array_get_count(collections) > 0)
            {
                printf("SUCCESS: Lista colectiilor\n");
                for (size_t i = 0; i < json_array_get_count(collections); i++)
                {
                    JSON_Object *coll = json_array_get_object(collections, i);
                    const char *title = json_object_get_string(coll, "title");
                    int id = (int)json_object_get_number(coll, "id");
                    printf("#%d: %s\n", id, title);
                }
            }
            json_value_free(val);
        }
        else
            printf("ERROR: Raspuns invalid\n");
    }
    else
        printf("ERROR: Raspuns invalid\n");

    free(request);
    free(response);
    close(sockfd);
}

void handle_get_collection()
{
    if (!jwt_token)
    {
        printf("ERROR: Trebuie să fii autentificat\n");
        return;
    }

    char id[16];
    printf("id=");
    fgets(id, sizeof(id), stdin);
    char *newline_ptr = strchr(id, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    char url[256];
    strcpy(url, "/api/v1/tema/library/collections/");
    strcat(url, id);

    int sockfd = open_connection(SERVER_IP, SERVER_PORT);
    char *request = compute_get_request(SERVER_IP, url, NULL, cookie, jwt_token);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    char *json_start = strstr(response, "\r\n\r\n");
    if (json_start)
    {
        json_start += 4;
        JSON_Value *val = json_parse_string(json_start);
        if (val)
        {
            JSON_Object *obj = json_value_get_object(val);
            const char *title = json_object_get_string(obj, "title");
            const char *owner = json_object_get_string(obj, "owner");

            printf("SUCCESS: Detalii colectie\n");
            printf("title: %s\n", title);
            if (owner)
                printf("owner: %s\n", owner);
            else
                printf("owner: (null)\n");

            JSON_Array *movies = json_object_get_array(obj, "movies");
            if (movies && json_array_get_count(movies) > 0)
            {
                // luam lista filmelor ca sa ne uitam de filmele cerute
                int sockfd_movies = open_connection(SERVER_IP, SERVER_PORT);
                char *request_movies = compute_get_request(SERVER_IP, "/api/v1/tema/library/movies", NULL, NULL, jwt_token);
                send_to_server(sockfd_movies, request_movies);
                char *response_movies = receive_from_server(sockfd_movies);

                JSON_Value *all_movies_val = json_parse_string(strstr(response_movies, "\r\n\r\n") + 4);
                JSON_Array *all_movies = json_object_get_array(json_value_get_object(all_movies_val), "movies");

                for (size_t i = 0; i < json_array_get_count(movies); i++)
                {
                    JSON_Object *movie = json_array_get_object(movies, i);
                    int movie_id = (int)json_object_get_number(movie, "id");
                    const char *movie_title = "null";

                    // cautam filmul
                    for (size_t j = 0; j < json_array_get_count(all_movies); j++)
                    {
                        JSON_Object *m = json_array_get_object(all_movies, j);
                        if ((int)json_object_get_number(m, "id") == movie_id)
                        {
                            movie_title = json_object_get_string(m, "title");
                            break;
                        }
                    }
                    printf("#%d: %s\n", movie_id, movie_title);
                }
                close(sockfd_movies);
            }
            else
                printf("ERROR: No movies in this collection\n");
        }
        else
            printf("ERROR: Raspuns invalid\n");
    }
    else
        printf("ERROR: Raspuns invalid\n");

    free(request);
    free(response);
    close(sockfd);
}

void handle_add_collection()
{
    if (!jwt_token)
    {
        printf("ERROR: Trebuie să fii autentificat\n");
        return;
    }

    char title[256];
    char num_movies_str[16];
    int num_movies, movie_ids[100];
    char movie_titles[100][256];

    printf("title=");
    fgets(title, sizeof(title), stdin);
    char *newline_ptr = strchr(title, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    printf("num_movies=");
    fgets(num_movies_str, sizeof(num_movies_str), stdin);
    newline_ptr = strchr(num_movies_str, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';
    num_movies = atoi(num_movies_str);

    // filmele disponibile
    int sockfd_movies = open_connection(SERVER_IP, SERVER_PORT);
    char *request_movies = compute_get_request(SERVER_IP, "/api/v1/tema/library/movies", NULL, NULL, jwt_token);
    send_to_server(sockfd_movies, request_movies);
    char *response_movies = receive_from_server(sockfd_movies);

    JSON_Value *movies_root = json_parse_string(strstr(response_movies, "\r\n\r\n") + 4);
    JSON_Array *movies_array = json_object_get_array(json_value_get_object(movies_root), "movies");

    // laum id ul filmelor
    for (int i = 0; i < num_movies; i++)
    {
        char movie_id_str[16];
        printf("movie_id[%d]=", i);
        fgets(movie_id_str, sizeof(movie_id_str), stdin);
        newline_ptr = strchr(movie_id_str, '\n');
        if (newline_ptr)
            *newline_ptr = '\0';
        movie_ids[i] = atoi(movie_id_str);

        // vedem daca exista acele filme
        int ok = 0;
        for (size_t j = 0; j < json_array_get_count(movies_array); j++)
        {
            JSON_Object *movie = json_array_get_object(movies_array, j);
            if ((int)json_object_get_number(movie, "id") == movie_ids[i])
            {
                ok = 1;
                strncpy(movie_titles[i], json_object_get_string(movie, "title"), 255);
                break;
            }
        }
        if (ok == 0)
        {
            printf("ERROR: Filmul cu id %d nu există\n", movie_ids[i]);
            return;
        }
    }

    // facem colectia far afilme in prima faza
    JSON_Value *root_value = json_value_init_object();
    JSON_Object *root_obj = json_value_get_object(root_value);
    json_object_set_string(root_obj, "title", title);

    char *body = json_serialize_to_string(root_value);
    int sockfd = open_connection(SERVER_IP, SERVER_PORT);
    char *request = compute_post_request(SERVER_IP, "/api/v1/tema/library/collections",
                                         "application/json", body, cookie, jwt_token);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    int collection_id = -1;
    if (strstr(response, "201 CREATED"))
    {
        char *json_start = strstr(response, "\r\n\r\n");
        if (json_start)
        {
            json_start += 4;
            JSON_Value *coll_val = json_parse_string(json_start);
            if (coll_val)
            {
                collection_id = (int)json_object_get_number(json_value_get_object(coll_val), "id");
                json_value_free(coll_val);
            }
        }

        printf("SUCCESS: Colecție adaugata\n");
        printf("title: %s\n", title);
        if (current_username)
            printf("owner: %s\n", current_username);
        else
            printf("owner: (null)\n");

        // acum adauga si filmele
        if (collection_id != -1 && num_movies > 0)
        {
            for (int i = 0; i < num_movies; i++)
            {
                char url[256];
                strcpy(url, "/api/v1/tema/library/collections/");
                sprintf(url + strlen(url), "%d/movies", collection_id);

                JSON_Value *movie_val = json_value_init_object();
                json_object_set_number(json_value_get_object(movie_val), "id", movie_ids[i]);
                char *movie_body = json_serialize_to_string(movie_val);

                int sockfd_movie = open_connection(SERVER_IP, SERVER_PORT);
                char *request_movie = compute_post_request(SERVER_IP, url,
                                                           "application/json", movie_body, cookie, jwt_token);
                send_to_server(sockfd_movie, request_movie);
                char *response_movie = receive_from_server(sockfd_movie);

                if (strstr(response_movie, "200 OK") || strstr(response_movie, "201 CREATED"))
                    printf("#%d: %s\n", movie_ids[i], movie_titles[i]);

                free(request_movie);
                free(response_movie);
                json_value_free(movie_val);
                json_free_serialized_string(movie_body);
                close(sockfd_movie);
            }
        }
    }
    else
        printf("ERROR: Creare esuata\n");

    close(sockfd);
    close(sockfd_movies);
}

void handle_delete_collection()
{
    if (!jwt_token)
    {
        printf("ERROR: Trebuie sa ai acces inainte\n");
        return;
    }

    char id[16];
    printf("id= ");
    fgets(id, sizeof(id), stdin);
    char *newline_ptr = strchr(id, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    char url[256];
    strcpy(url, "/api/v1/tema/library/collections/");
    strcat(url, id);

    int sockfd = open_connection(SERVER_IP, SERVER_PORT);
    char *request = compute_delete_request(SERVER_IP, url, cookie, jwt_token);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK"))
        printf("SUCCESS: Colectie stearsa\n");
    else
        printf("ERROR: Stergere esuata\n");

    free(request);
    free(response);
    close(sockfd);
}

void handle_add_movie_to_collection()
{
    if (!jwt_token)
    {
        printf("ERROR: Trebuie sa ai acces lianinte\n");
        return;
    }

    char collection_id[16], movie_id[16];
    printf("collection_id=");
    fgets(collection_id, sizeof(collection_id), stdin);
    char *newline_ptr = strchr(collection_id, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    printf("movie_id=");
    fgets(movie_id, sizeof(movie_id), stdin);
    newline_ptr = strchr(movie_id, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    JSON_Value *root_value = json_value_init_object();
    JSON_Object *root_object = json_value_get_object(root_value);
    json_object_set_number(root_object, "id", atoi(movie_id));

    char *serial_string = json_serialize_to_string(root_value);

    char url[256];
    strcpy(url, "/api/v1/tema/library/collections/");
    strcat(url, collection_id);
    strcat(url, "/movies");
    int sockfd = open_connection(SERVER_IP, SERVER_PORT);
    char *request = compute_post_request(SERVER_IP, url,
                                         "application/json", serial_string, cookie, jwt_token);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK") || strstr(response, "201 CREATED"))
        printf("SUCCESS: Film adaugat in colectie\n");
    else
        printf("ERROR: Adaugare esuata\n");

    json_value_free(root_value);
    json_free_serialized_string(serial_string);
    close(sockfd);
}

void handle_delete_movie_from_collection()
{
    if (!jwt_token)
    {
        printf("ERROR: Trebuie sa ai acces inainte\n");
        return;
    }

    char collection_id[16], movie_id[16];
    printf("collection_id=");
    fgets(collection_id, sizeof(collection_id), stdin);
    char *newline_ptr = strchr(collection_id, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    printf("movie_id=");
    fgets(movie_id, sizeof(movie_id), stdin);
    newline_ptr = strchr(movie_id, '\n');
    if (newline_ptr)
        *newline_ptr = '\0';

    char url[256];
    strcpy(url, "/api/v1/tema/library/collections/");
    strcat(url, collection_id);
    strcat(url, "/movies/");
    strcat(url, movie_id);

    int sockfd = open_connection(SERVER_IP, SERVER_PORT);
    char *request = compute_delete_request(SERVER_IP, url, cookie, jwt_token);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK"))
        printf("SUCCESS: Film sters din colectie\n");
    else
        printf("ERROR: Stergere esuata\n");

    free(request);
    free(response);
    close(sockfd);
}

int main(void)
{
    char *command = NULL;
    char *line = NULL;

    while (1)
    {
        line = read_line();

        command = strtok(line, " \n");
        if (!command)
        {
            free(line);
            continue;
        }

        if (strcmp(command, "login_admin") == 0)
        {
            handle_login_admin();
        }
        else if (strcmp(command, "add_user") == 0)
        {
            handle_add_user();
        }
        else if (strcmp(command, "get_users") == 0)
        {
            handle_get_users();
        }
        else if (strcmp(command, "delete_user") == 0)
        {
            handle_delete_user();
        }
        else if (strcmp(command, "login") == 0)
        {
            handle_login();
        }
        else if (strcmp(command, "get_access") == 0)
        {
            handle_get_access();
        }
        else if (strcmp(command, "get_movies") == 0)
        {
            handle_get_movies();
        }
        else if (strcmp(command, "get_movie") == 0)
        {
            handle_get_movie();
        }
        else if (strcmp(command, "add_movie") == 0)
        {
            handle_add_movie();
        }
        else if (strcmp(command, "delete_movie") == 0)
        {
            handle_delete_movie();
        }
        else if (strcmp(command, "update_movie") == 0)
        {
            handle_update_movie();
        }
        else if (strcmp(command, "get_collections") == 0)
        {
            handle_get_collections();
        }
        else if (strcmp(command, "get_collection") == 0)
        {
            handle_get_collection();
        }
        else if (strcmp(command, "add_collection") == 0)
        {
            handle_add_collection();
        }
        else if (strcmp(command, "delete_collection") == 0)
        {
            handle_delete_collection();
        }
        else if (strcmp(command, "add_movie_to_collection") == 0)
        {
            handle_add_movie_to_collection();
        }
        else if (strcmp(command, "delete_movie_from_collection") == 0)
        {
            handle_delete_movie_from_collection();
        }
        else if (strcmp(command, "logout_admin") == 0)
        {
            handle_logout_admin();
        }
        else if (strcmp(command, "logout") == 0)
        {
            handle_logout();
        }
        else if (strcmp(command, "exit") == 0)
        {
            free(line);
            break;
        }
    }

    big_free();
    return 0;
}