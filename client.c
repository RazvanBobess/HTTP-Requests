#include <stdio.h>      /* printf, sprintf */
#include <stdlib.h>     /* exit, atoi, malloc, free */
#include <unistd.h>     /* read, write, close */
#include <string.h>     /* memcpy, memset */
#include <sys/socket.h> /* socket, connect */
#include <netinet/in.h> /* struct sockaddr_in, struct sockaddr */
#include <netdb.h>      /* struct hostent, gethostbyname */
#include <arpa/inet.h>

#include "helpers.h"
#include "parson.h"
#include "requests.h"

char *session_cookie = NULL;
char *token_JWT = NULL;

// Function to handle login

void handle_login(char *host_ip, int sockfd, char *port) {
    char username[USERNAME_PASSWORD_SIZE];
    char password[USERNAME_PASSWORD_SIZE];

    printf("username=");
    if (fgets(username, sizeof(username), stdin) == NULL) {
        fprintf(stderr, "Error reading username\n");
        return;
    }
    username[strcspn(username, "\n")] = '\0';

    printf("password=");
    if (fgets(password, sizeof(password), stdin) == NULL) {
        fprintf(stderr, "Error reading password\n");
        return;
    }
    password[strcspn(password, "\n")] = '\0';

    char *message;
    char response[MAX_RESPONSE_SIZE];
    int bytes_sent, bytes_received;

    JSON_Value *json_value = json_value_init_object();
    JSON_Object *root_object = json_value_get_object(json_value);

    json_object_set_string(root_object, "username", username);
    json_object_set_string(root_object, "password", password);

    char *serialized_string = json_serialize_to_string(json_value);

    message = compute_post_request(host_ip, port, "/api/v1/tema/admin/login", serialized_string, NULL, NULL); 

    json_free_serialized_string(serialized_string);
    json_value_free(json_value);

    bytes_sent = send(sockfd, message, strlen(message), 0);
    if (bytes_sent < 0) {
        fprintf(stderr, "Error sending request to server\n");
        free(message);
        return;
    }

    bytes_received = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_received < 0) {
        fprintf(stderr, "Error receiving response from server\n");
        free(message);
        return;
    }

    response[bytes_received] = '\0';

    int error_code = check_error_header(response);
    if (error_code != 0) {
        compute_error_message(response);
        free(message);
        return;
    }

    if (strstr(response, "200 OK") != NULL) {
        printf("SUCCESS: Admin autentificat cu succes\n");
        char *token_start = strstr(response, "Set-Cookie: session=");

        if (token_start != NULL) {
            token_start += strlen("Set-Cookie: session=");
            char *end = strchr(token_start, ';');

            if (end) {
                size_t length = end - token_start;
                if (session_cookie != NULL) {
                    free(session_cookie);
                }
                session_cookie = malloc(length + 1);
                strncpy(session_cookie, token_start, length);
                session_cookie[length] = '\0';
            } else {
                printf("ERROR: Could not parse session cookie\n");
                return;
            }
        }
    } else {
        compute_error_message(response);
    }

    free(message);
}

// Function to handle add user

void handle_add_user(char *host_ip, int sockfd, char *port) {

    char username[USERNAME_PASSWORD_SIZE];
    char password[USERNAME_PASSWORD_SIZE];

    char *message;
    char response[MAX_RESPONSE_SIZE];

    printf("username=");
    if (fgets(username, sizeof(username), stdin) == NULL) {
        fprintf(stderr, "Error reading username\n");
        return;
    }
    username[strcspn(username, "\n")] = '\0';

    for (char *aux = username; *aux; aux++) {
        if (*aux == ' ') {
            fprintf(stderr, "Error: Username cannot contain spaces\n");
            return;
        }
    }

    printf("password=");
    if (fgets(password, sizeof(password), stdin) == NULL) {
        fprintf(stderr, "Error reading password\n");
        return;
    }
    password[strcspn(password, "\n")] = '\0';

    JSON_Value *json_value = json_value_init_object();
    JSON_Object *root_object = json_value_get_object(json_value);

    json_object_set_string(root_object, "username", username);
    json_object_set_string(root_object, "password", password);

    char *serialized_string = json_serialize_to_string(json_value);

    message = compute_post_request(host_ip, port, "/api/v1/tema/admin/users", serialized_string, session_cookie, NULL);

    json_free_serialized_string(serialized_string);
    json_value_free(json_value);

    int bytes_sent = send(sockfd, message, strlen(message), 0);
    if (bytes_sent < 0) {
        fprintf(stderr, "Error sending request to server\n");
        free(message);
        return;
    }

    int recv_bytes = recv(sockfd, response, sizeof(response) - 1, 0);
    if (recv_bytes < 0) {
        fprintf(stderr, "Error receiving response from server\n");
        free(message);
        return;
    }
    response[recv_bytes] = '\0';
    
    int error_code = check_error_header(response);
    if (error_code != 0) {
        compute_error_message(response);
        free(message);
        return;
    }

    if (strstr(response, "201 CREATED") != NULL) {
        printf("SUCCESS: Utilizator adăugat cu succes\n");
    } else {
        compute_error_message(response);
    }
    free(message);
}

// Function to handle get users

void handle_get_users(char *host_ip, int sockfd, char *port) {
    char *message;
    char response[MAX_RESPONSE_SIZE];

    message = compute_get_request(host_ip, port, "/api/v1/tema/admin/users", session_cookie, NULL);

    int bytes_sent = send(sockfd, message, strlen(message), 0);
    if (bytes_sent < 0) {
        fprintf(stderr, "Error sending request to server\n");
        free(message);
        return;
    }

    int bytes_recv = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_recv < 0) {
        fprintf(stderr, "Error receiving response from server\n");
        free(message);
        return;
    }
    response[bytes_recv] = '\0';

    int error_code = check_error_header(response);
    if (error_code != 0) {
        compute_error_message(response);
        free(message);
        return;
    }

    char *json_start = strstr(response, "\r\n\r\n");
    if (json_start == NULL) {
        fprintf(stderr, "Error: Invalid response format\n");
        return;
    }
    json_start += 4;

    JSON_Value *json_response = json_parse_string(json_start);
    if (json_response == NULL) {
        fprintf(stderr, "Error: Could not parse JSON response\n");
        return;
    }

    JSON_Object *json_obj = json_value_get_object(json_response);

    const char *error_message = json_object_get_string(json_obj, "error");
    if (error_message != NULL) {
        printf("ERROR: %s\n", error_message);
        json_value_free(json_response);
        free(message);
        return;
    }

    JSON_Array *json_array = json_object_get_array(json_obj, "users");
    if (json_array == NULL) {
        fprintf(stderr, "Error: Could not get users array\n");
        json_value_free(json_response);
        return;
    }

    printf("SUCCESS: Lista utilizatorilor\n");
    for (size_t i = 0; i < json_array_get_count(json_array); i++) {
        JSON_Object *user = json_array_get_object(json_array, i);
        const char *username = json_object_get_string(user, "username");
        const char *password = json_object_get_string(user, "password");
        if (username && password) {
            printf("#%zu %s:%s\n", i + 1, username, password);
        }
    }
    json_value_free(json_response);
    free(message);
}

// Function to handle delete user

void handle_delete_user(char *host_ip, int sockfd, char *port) {
    char username[USERNAME_PASSWORD_SIZE];
    printf("username=");
    if (fgets(username, sizeof(username), stdin) == NULL) {
        fprintf(stderr, "Error reading username\n");
        return;
    }
    username[strcspn(username, "\n")] = '\0';

    for (char *aux = username; *aux; aux++) {
        if (*aux == ' ') {
            fprintf(stderr, "Error: Username cannot contain spaces\n");
            return;
        }
    }

    char *message;
    char response[MAX_RESPONSE_SIZE];

    JSON_Value *json_value = json_value_init_object();
    JSON_Object *root_object = json_value_get_object(json_value);

    json_object_set_string(root_object, "username", username);

    char *serialized_string = json_serialize_to_string(json_value);

    char url[MAX_MESSAGE_SIZE];
    snprintf(url, sizeof(url), "/api/v1/tema/admin/users/%s", username);

    message = compute_delete_request(host_ip, port, url, serialized_string, session_cookie, NULL);

    json_free_serialized_string(serialized_string);
    json_value_free(json_value);

    int bytes_sent = send(sockfd, message, strlen(message), 0);
    if (bytes_sent < 0) {
        fprintf(stderr, "Error sending request to server\n");
        free(message);
        return;
    }

    int bytes_received = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_received < 0) {
        fprintf(stderr, "Error receiving response from server\n");
        free(message);
        return;
    }
    response[bytes_received] = '\0';

    int error_code = check_error_header(response);
    if (error_code != 0) {
        compute_error_message(response);
        free(message);
        return;
    }

    if (strstr(response, "200 OK") != NULL) {
        printf("SUCCESS: Utilizator sters cu succes\n");
    } else {
        compute_error_message(response);
    }
    free(message);
}

// Function to handle logout admin

void handle_logout_admin(char *host_ip, int sockfd, char *port) {
    char *message;
    char response[MAX_RESPONSE_SIZE];

    message = compute_get_request(host_ip, port, "/api/v1/tema/admin/logout", session_cookie, NULL);

    int bytes_sent = send(sockfd, message, strlen(message), 0);
    if (bytes_sent < 0) {
        fprintf(stderr, "Error sending request to server\n");
        free(message);
        return;
    }

    int bytes_recv = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_recv < 0) {
        fprintf(stderr, "Error receiving response from server\n");
        free(message);
        return;
    }
    response[bytes_recv] = '\0';

    int error_code = check_error_header(response);
    if (error_code != 0) {
        compute_error_message(response);
        free(message);
        return;
    }

    char *expected_response = strstr(response, "\r\n\r\n");
    if (expected_response != NULL) {
        expected_response += 4;

        JSON_Value *json_response = json_parse_string(expected_response);
        if (json_response != NULL) {
            JSON_Object *json_obj = json_value_get_object(json_response);
            const char *message = json_object_get_string(json_obj, "message");
            const char *error_message = json_object_get_string(json_obj, "error");

            if (message && strstr(message, "Admin logged out successfully") != NULL) {
                printf("SUCCESS: admin delogoat\n");
                session_cookie[0] = '\0';
            } else if(error_message) {
                printf("ERROR: %s\n", error_message);
            }
            json_value_free(json_response);
        } else {
            fprintf(stderr, "Error: Could not parse JSON response\n");
        }
    } else {
        compute_error_message(response);
    }

    free(message);
}

// Function to handle login user

void handle_login_user(char *host_ip, int sockfd, char *port) {
    char admin_username[USERNAME_PASSWORD_SIZE];
    char username[USERNAME_PASSWORD_SIZE];
    char password[USERNAME_PASSWORD_SIZE];

    printf("admin_username=");
    if (fgets(admin_username, sizeof(admin_username), stdin) == NULL) {
        fprintf(stderr, "Error reading admin username\n");
        return;
    }
    admin_username[strcspn(admin_username, "\n")] = '\0';

    printf("username=");
    if (fgets(username, sizeof(username), stdin) == NULL) {
        fprintf(stderr, "Error reading username\n");
        return;
    }
    username[strcspn(username, "\n")] = '\0';

    printf("password=");
    if (fgets(password, sizeof(password), stdin) == NULL) {
        fprintf(stderr, "Error reading password\n");
        return;
    }
    password[strcspn(password, "\n")] = '\0';

    char *message;
    char response[MAX_RESPONSE_SIZE];

    JSON_Value *json_value = json_value_init_object();
    JSON_Object *root_object = json_value_get_object(json_value);

    json_object_set_string(root_object, "admin_username", admin_username);
    json_object_set_string(root_object, "username", username);
    json_object_set_string(root_object, "password", password);

    char *serialized_string = json_serialize_to_string(json_value);

    message = compute_post_request(host_ip, port, "/api/v1/tema/user/login", serialized_string, session_cookie, token_JWT);

    json_free_serialized_string(serialized_string);
    json_value_free(json_value);

    int bytes_sent = send(sockfd, message, strlen(message), 0);
    if (bytes_sent < 0) {
        fprintf(stderr, "Error sending request to server\n");
        free(message);
        return;
    }

    int bytes_recv = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_recv < 0) {
        fprintf(stderr, "Error receiving response from server\n");
        free(message);
        return;
    }
    response[bytes_recv] = '\0';

    int error_code = check_error_header(response);
    if (error_code != 0) {
        compute_error_message(response);
        free(message);
        return;
    }

    if (strstr(response, "200 OK") != NULL) {
        char *token_start = strstr(response, "Set-Cookie: session=");
        if (token_start != NULL) {
            token_start += strlen("Set-Cookie: session=");
            char *end = strchr(token_start, '\r');

            if (end != NULL) {
                size_t length = end - token_start;
                session_cookie = malloc(length + 1);
                strncpy(session_cookie, token_start, length);
                session_cookie[length] = '\0';
                printf("SUCCESS: Autentificare reusita\n");
            } else {
                printf("ERROR: Could not parse JWT token\n");
                return;
            }
        }
    } else {
        compute_error_message(response);
    }
    free(message);
}

// Function to handle get access

void handle_get_access(char *host_ip, int sockfd, char *port) {
    char *message;
    char response[MAX_RESPONSE_SIZE];

    message = compute_get_request(host_ip, port, "/api/v1/tema/library/access", session_cookie, NULL);

    int bytes_sent = send(sockfd, message, strlen(message), 0);
    if (bytes_sent < 0) {
        fprintf(stderr, "Error sending request to server\n");
        free(message);
        return;
    }

    int bytes_recv = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_recv < 0) {
        fprintf(stderr, "Error receiving response from server\n");
        free(message);
        return;
    }
    response[bytes_recv] = '\0';

    int error_code = check_error_header(response);
    if (error_code != 0) {
        compute_error_message(response);
        free(message);
        return;
    }

    char *j_start = strstr(response, "\r\n\r\n");
    if (j_start == NULL) {
        fprintf(stderr, "Error: Invalid response format\n");
        free(message);
        return;
    }

    j_start += 4;
    JSON_Value *json_response = json_parse_string(j_start);
    if (json_response == NULL) {
        fprintf(stderr, "Error: Could not parse JSON response\n");
        free(message);
        return;
    }

    JSON_Object *json_obj = json_value_get_object(json_response);
    const char *token = json_object_get_string(json_obj, "token");

    if (token != NULL) {
        if (token_JWT != NULL) {
            free(token_JWT);
        }
        token_JWT = malloc(strlen(token) + 1);
        strcpy(token_JWT, token);
        token_JWT[strcspn(token_JWT, "\n")] = '\0';
        printf("SUCCESS: JWT token obtinut\n");
    } else {
        compute_error_message(response);
    }

    free(message);
}

// Function to handle logout

void handle_logout(char *host_ip, int sockfd, char *port) {
    char *message;
    char response[MAX_RESPONSE_SIZE];

    message = compute_get_request(host_ip, port, "/api/v1/tema/user/logout", session_cookie, NULL);

    int bytes_sent = send(sockfd, message, strlen(message), 0);
    if (bytes_sent < 0) {
        fprintf(stderr, "Error sending request to server\n");
        free(message);
        return;
    }

    int bytes_recv = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_recv < 0) {
        fprintf(stderr, "Error receiving response from server\n");
        free(message);
        return;
    }
    response[bytes_recv] = '\0';

    int error_code = check_error_header(response);
    if (error_code != 0) {
        compute_error_message(response);
        free(message);
        return;
    }

    char *json_start = strstr(response, "\r\n\r\n");
    if (json_start == NULL) {
        fprintf(stderr, "Error: Invalid response format\n");
        free(message);
        return;
    }

    json_start += 4;
    JSON_Value *json_response = json_parse_string(json_start);

    if (json_response == NULL) {
        fprintf(stderr, "Error: Could not parse JSON response\n");
        free(message);
        return;
    }

    JSON_Object *json_obj = json_value_get_object(json_response);
    const char *message_str = json_object_get_string(json_obj, "message");
    const char *error_message = json_object_get_string(json_obj, "error");

    if (message_str && strstr(message_str, "logged out successfully") != NULL) {
        printf("SUCCESS: Logout reusit\n");
        session_cookie[0] = '\0';
    } else if (error_message) {
        compute_error_message(response);
    } else {
        fprintf(stderr, "Error: Could not parse logout response\n");
    }
    free(message);
}

// Function to get the list of movies

void handle_get_movies(char *host_ip, int sockfd, char *port) {

    char *message;
    char response[MAX_RESPONSE_SIZE];

    message = compute_get_request(host_ip, port, "/api/v1/tema/library/movies", session_cookie, token_JWT);

    int bytes_sent = send(sockfd, message, strlen(message), 0);
    if (bytes_sent < 0) {
        fprintf(stderr, "Error sending request to server\n");
        free(message);
        return;
    }

    int bytes_recv = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_recv < 0) {
        fprintf(stderr, "Error receiving response from server\n");
        free(message);
        return;
    }
    response[bytes_recv] = '\0';

    int error_code = check_error_header(response);
    if (error_code != 0) {
        compute_error_message(response);
        free(message);
        return;
    }

    char *json_start = strstr(response, "\r\n\r\n");
    if (json_start == NULL) {
        fprintf(stderr, "Error: Invalid response format\n");
        free(message);
        return;
    }

    json_start += 4;
    JSON_Value *json_response = json_parse_string(json_start);
    if (json_response == NULL) {
        fprintf(stderr, "Error: Could not parse JSON response\n");
        free(message);
        return;
    }
    JSON_Object *json_obj = json_value_get_object(json_response);
    JSON_Array *json_array = json_object_get_array(json_obj, "movies");

    if (json_array == NULL) {
        fprintf(stderr, "Error: Could not get movies array\n");
        json_value_free(json_response);
        free(message);
        return;
    }

    printf("SUCCESS: Lista filmelor\n");
    for (size_t i = 0; i < json_array_get_count(json_array); i++) {
        JSON_Object *movie = json_array_get_object(json_array, i);
        const char *title = json_object_get_string(movie, "title");
        const int id = json_object_get_number(movie, "id");
        if (title) {
            printf("#%d %s\n", id, title);
        }
    }
    free(message);
}

// Function to get movie information

void handle_movie_info(char *host_ip, int sockfd, char *port) {

    char movie_id[50];
    printf("id=");
    if (fgets(movie_id, sizeof(movie_id), stdin) == NULL) {
        fprintf(stderr, "Error reading movie ID\n");
        return;
    }
    movie_id[strcspn(movie_id, "\n")] = '\0';

    char *message;
    char response[MAX_RESPONSE_SIZE];

    char url[MAX_MESSAGE_SIZE];
    snprintf(url, sizeof(url), "/api/v1/tema/library/movies/%s", movie_id);

    message = compute_get_request(host_ip, port, url, session_cookie, token_JWT);

    int bytes_sent = send(sockfd, message, strlen(message), 0);
    if (bytes_sent < 0) {
        fprintf(stderr, "Error sending request to server\n");
        free(message);
        return;
    }

    int bytes_recv = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_recv < 0) {
        fprintf(stderr, "Error receiving response from server\n");
        free(message);
        return;
    }
    response[bytes_recv] = '\0';

    int error_code = check_error_header(response);
    if (error_code != 0) {
        compute_error_message(response);
        free(message);
        return;
    }

    if (strstr(response, "200 OK") != NULL) {
        char *json_start = strstr(response, "\r\n\r\n");
        if (json_start) {
            json_start += 4;
            
            JSON_Value *json_response = json_parse_string(json_start);
            if (json_response != NULL) {
                JSON_Object *json_obj = json_value_get_object(json_response);
                
                const char *title = json_object_get_string(json_obj, "title");
                const int year = json_object_get_number(json_obj, "year");
                const char *description = json_object_get_string(json_obj, "description");
                const char *rating = json_object_get_string(json_obj, "rating");

                if (title && description && rating) {
                    printf("SUCCESS: Film gasit\n");
                    printf("title: %s\n", title);
                    printf("year: %d\n", year);
                    printf("description: %s\n", description);
                    printf("rating: %s\n", rating);
                } else {
                    printf("ERROR: Missing movie details\n");
                    json_value_free(json_response);
                    free(message);
                    return;
                }

                json_value_free(json_response);
            } else {
                fprintf(stderr, "Error: Could not parse JSON response\n");
            }
        }
    } else {
        compute_error_message(response);
    }
    free(message);
}

// Function to add a movie

void  handle_add_movie(char *host_ip, int sockfd, char *port) {

    char title[SHORT_MOVIE_SIZE];
    char year[SHORT_MOVIE_SIZE];
    char description[DESCRIPTION_SIZE];
    char rating[SHORT_MOVIE_SIZE];

    printf("title=");
    if (fgets(title, sizeof(title), stdin) == NULL) {
        fprintf(stderr, "Error reading title\n");
        return;
    }
    title[strcspn(title, "\n")] = '\0';

    printf("year=");
    if (fgets(year, sizeof(year), stdin) == NULL) {
        fprintf(stderr, "Error reading year\n");
        return;
    }
    year[strcspn(year, "\n")] = '\0';

    printf("description=");
    if (fgets(description, sizeof(description), stdin) == NULL) {
        fprintf(stderr, "Error reading description\n");
        return;
    }
    description[strcspn(description, "\n")] = '\0';

    printf("rating=");
    if (fgets(rating, sizeof(rating), stdin) == NULL) {
        fprintf(stderr, "Error reading rating\n");
        return;
    }
    rating[strcspn(rating, "\n")] = '\0';

    float rating_float = atof(rating);

    char *message;
    char response[MAX_RESPONSE_SIZE];

    JSON_Value *json_value = json_value_init_object();
    JSON_Object *root_object = json_value_get_object(json_value);

    json_object_set_string(root_object, "title", title);
    json_object_set_string(root_object, "year", year);
    json_object_set_string(root_object, "description", description);
    json_object_set_number(root_object, "rating", rating_float);

    char *serialized_string = json_serialize_to_string(json_value);

    message = compute_post_request(host_ip, port, "/api/v1/tema/library/movies", serialized_string, session_cookie, token_JWT);

    json_free_serialized_string(serialized_string);
    json_value_free(json_value);

    int bytes_sent = send(sockfd, message, strlen(message), 0);
    if (bytes_sent < 0) {
        fprintf(stderr, "Error sending request to server\n");
        free(message);
        return;
    }

    int bytes_recv = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_recv < 0) {
        fprintf(stderr, "Error receiving response from server\n");
        free(message);
        return;
    }
    response[bytes_recv] = '\0';

    int is_error = check_error_header(response);
    if (is_error != 0) {
        compute_error_message(response);
        free(message);
        return;
    }

    char *json_start = strstr(response, "\r\n\r\n");
    if (json_start) {
        json_start += 4;
        JSON_Value *json_rep = json_parse_string(json_start);

        if (json_rep != NULL) {
            JSON_Object *json_obj = json_value_get_object(json_rep);
            const char *error_message = json_object_get_string(json_obj, "error");
            const char *title_resp = json_object_get_string(json_obj, "title");
            if (title_resp != NULL) {
                printf("SUCCESS: Film adaugat cu succes\n");
            } else if (error_message != NULL) {
                printf("ERROR: %s\n", error_message);
            } else {
                printf("ERROR: Unknown error occurred\n");
            }
            json_value_free(json_rep);
        } else {
            fprintf(stderr, "Error: Could not parse JSON response\n");
        }
    }
    free(message);
}

// Function to delete a movie

void handle_delete_movie(char *host_ip, int sockfd, char *port) {
    
    char movie_id[10];
    printf("id=");
    if (fgets(movie_id, sizeof(movie_id), stdin) == NULL) {
        fprintf(stderr, "Error reading movie ID\n");
        return;
    }
    movie_id[strcspn(movie_id, "\n")] = '\0';

    char *message;
    char response[MAX_RESPONSE_SIZE];

    char url[MAX_MESSAGE_SIZE];
    snprintf(url, sizeof(url), "/api/v1/tema/library/movies/%s", movie_id);

    message = compute_delete_request(host_ip, port, url, NULL, session_cookie, token_JWT);

    int bytes_sent = send(sockfd, message, strlen(message), 0);
    if (bytes_sent < 0) {
        fprintf(stderr, "Error sending request to server\n");
        free(message);
        return;
    }

    int bytes_recv = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_recv < 0) {
        fprintf(stderr, "Error receiving response from server\n");
        free(message);
        return;
    }
    response[bytes_recv] = '\0';

    int error_code = check_error_header(response);
    if (error_code != 0) {
        compute_error_message(response);
        free(message);
        return;
    }

    char *json_start = strstr(response, "\r\n\r\n");
    if (json_start) {
        json_start += 4;
        JSON_Value *json_response = json_parse_string(json_start);
        if (json_response != NULL) {
            JSON_Object *json_obj = json_value_get_object(json_response);
            const char *error_message = json_object_get_string(json_obj, "error");
            if (error_message != NULL) {
                printf("ERROR: %s\n", error_message);
            } else {
                printf("SUCCESS: filmul a fost sters cu succes\n");
            }
            json_value_free(json_response);
        } else {
            fprintf(stderr, "Error: Could not parse JSON response\n");
        }
    } else {
        fprintf(stderr, "Error: Invalid response format\n");
    }
    free(message);
}

// Function to update a movie

void handle_update_movie(char *host_ip, int sockfd, char *port) {

    char movie_id[10];
    char title[SHORT_MOVIE_SIZE];
    char year[SHORT_MOVIE_SIZE];
    char description[DESCRIPTION_SIZE];
    char rating[SHORT_MOVIE_SIZE];

    printf("id=");
    if (fgets(movie_id, sizeof(movie_id), stdin) == NULL) {
        fprintf(stderr, "Error reading movie ID\n");
        return;
    }
    movie_id[strcspn(movie_id, "\n")] = '\0';

    printf("title=");
    if (fgets(title, sizeof(title), stdin) == NULL) {
        fprintf(stderr, "Error reading title\n");
        return;
    }
    title[strcspn(title, "\n")] = '\0';

    printf("year=");
    if (fgets(year, sizeof(year), stdin) == NULL) {
        fprintf(stderr, "Error reading year\n");
        return;
    }
    year[strcspn(year, "\n")] = '\0';

    int year_int = atoi(year);

    printf("description=");
    if (fgets(description, sizeof(description), stdin) == NULL) {
        fprintf(stderr, "Error reading description\n");
        return;
    }
    description[strcspn(description, "\n")] = '\0';

    printf("rating=");
    if (fgets(rating, sizeof(rating), stdin) == NULL) {
        fprintf(stderr, "Error reading rating\n");
        return;
    }
    rating[strcspn(rating, "\n")] = '\0';

    float rating_float = atof(rating);

    char message[MAX_MESSAGE_SIZE];
    char response[MAX_RESPONSE_SIZE];

    JSON_Value *json_value = json_value_init_object();
    JSON_Object *root_object = json_value_get_object(json_value);

    json_object_set_string(root_object, "title", title);
    json_object_set_number(root_object, "year", year_int);
    json_object_set_string(root_object, "description", description);
    json_object_set_number(root_object, "rating", rating_float);

    char *serialized_string = json_serialize_to_string(json_value);

    snprintf(message, sizeof(message),
            "PUT /api/v1/tema/library/movies/%s HTTP/1.1\r\n"
            "Host: %s:%s\r\n"
            "Content-Type: application/json\r\n"
            "Content-Length: %zu\r\n"
            "Connection: keep-alive\r\n"
            "Authorization: Bearer %s\r\n"
            "Cookie: session=%s\r\n"
            "\r\n"
            "%s",
            movie_id, host_ip, port, strlen(serialized_string), token_JWT, session_cookie, serialized_string);

    json_free_serialized_string(serialized_string);
    json_value_free(json_value);

    int bytes_sent = send(sockfd, message, strlen(message), 0);
    if (bytes_sent < 0) {
        fprintf(stderr, "Error sending request to server\n");
        return;
    }

    int bytes_recv = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_recv < 0) {
        fprintf(stderr, "Error receiving response from server\n");
        return;
    }
    response[bytes_recv] = '\0';

    int error_code = check_error_header(response);
    if (error_code != 0) {
        compute_error_message(response);
        return;
    }

    char *json_s = strstr(response, "\r\n\r\n");
    if (json_s != NULL) {
        json_s += 4;
        JSON_Value *json_response = json_parse_string(json_s);
        if (json_response != NULL) {
            JSON_Object *json_obj = json_value_get_object(json_response);
            const char *error_message = json_object_get_string(json_obj, "error");
            const char *title_resp = json_object_get_string(json_obj, "title");
            if (title_resp != NULL) {
                printf("SUCCESS: Film actualizat cu succes\n");
            } else if (error_message != NULL) {
                printf("ERROR: %s\n", error_message);
            } else {
                printf("ERROR: Unknown error occurred\n");
            }
            json_value_free(json_response);
        } else {
            fprintf(stderr, "Error: Could not parse JSON response\n");
        }
    } else {
        fprintf(stderr, "Error: Invalid response format\n");
    }
}

// Function to get collections

void handle_get_collections(char *host_ip, int sockfd, char *port) {
    char *message = compute_get_request(host_ip, port, "/api/v1/tema/library/collections", session_cookie, token_JWT);
    char response[MAX_RESPONSE_SIZE];

    if (send(sockfd, message, strlen(message), 0) < 0) {
        perror("send");
        free(message);
        return;
    }

    int bytes_recv = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_recv < 0) {
        perror("recv");
        free(message);
        return;
    }
    response[bytes_recv] = '\0';
    free(message);

    if (check_error_header(response) != 0) {
        compute_error_message(response);
        return;
    }

    char *json_start = strstr(response, "\r\n\r\n");
    if (!json_start) {
        fprintf(stderr, "Error: Invalid HTTP format\n");
        return;
    }

    JSON_Value *json = json_parse_string(json_start + 4);
    if (!json) {
        fprintf(stderr, "Error: Failed to parse JSON\n");
        return;
    }

    if (json_value_get_type(json) == JSONObject) {
        JSON_Object *obj = json_value_get_object(json);
        if (json_object_get_string(obj, "error")) {
            printf("ERROR: %s\n", json_object_get_string(obj, "error"));
            json_value_free(json);
            return;
        }

        JSON_Array *collections = json_object_get_array(obj, "collections");
        if (!collections) {
            fprintf(stderr, "Error: Missing collections\n");
            json_value_free(json);
            return;
        }

        printf("SUCCESS: Lista colectiilor\n");
        for (size_t i = 0; i < json_array_get_count(collections); i++) {
            JSON_Object *col = json_array_get_object(collections, i);
            printf("#%d: %s\n", (int)json_object_get_number(col, "id"), json_object_get_string(col, "title"));
        }
    } else {
        printf("ERROR: Unexpected JSON format\n");
    }

    json_value_free(json);
}

// Function to add a movie to a collection

int handle_add_movie_to_collection(char *host_ip, int sockfd, char *port, char *collection_id, int movie_id, int check1) {

    JSON_Value *json_value = json_value_init_object();
    JSON_Object *root_object = json_value_get_object(json_value);

    json_object_set_number(root_object, "id", movie_id);

    char *serialized_string = json_serialize_to_string(json_value);

    char *message;
    char response[MAX_RESPONSE_SIZE];

    char url[MAX_MESSAGE_SIZE];
    snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%s/movies", collection_id);

    message = compute_post_request(host_ip, port, url, serialized_string, session_cookie, token_JWT);

    json_free_serialized_string(serialized_string);
    json_value_free(json_value);

    int bytes_sent = send(sockfd, message, strlen(message), 0);
    if (bytes_sent < 0) {
        fprintf(stderr, "Error sending request to server\n");
        free(message);
        return -1;
    }

    int bytes_recv = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_recv < 0) {
        fprintf(stderr, "Error receiving response from server\n");
        free(message);
        return -1;
    }
    response[bytes_recv] = '\0';

    int error_code = check_error_header(response);
    if (error_code != 0) {
        compute_error_message(response);
        free(message);
        return -1;
    }

    char *json_start = strstr(response, "\r\n\r\n");
    if (json_start == NULL) {
        fprintf(stderr, "Error: Invalid response format\n");
        free(message);
        return -1;
    }
    json_start += 4;

    JSON_Value *json_response = json_parse_string(json_start);
    if (json_response == NULL) {
        fprintf(stderr, "Error: Could not parse JSON response\n");
        free(message);
        return -1;
    }

    JSON_Object *json_obj = json_value_get_object(json_response);
    const char *error_message = json_object_get_string(json_obj, "error");
    if (error_message != NULL) {
        if (check1 == 1) printf("ERROR: %s\n", error_message);
        json_value_free(json_response);
        free(message);
        return -1;
    }

    if (check1 == 1) printf("SUCCESS: Film adaugat in colectie\n");

    json_value_free(json_response);
    free(message);
    return 0;
}

// Function to add a collection

void handle_add_collection(char *host_ip, int sockfd, char *port) {
    char title[SHORT_MOVIE_SIZE];
    int number_of_movies;

    printf("title=");
    if (fgets(title, sizeof(title), stdin) == NULL) {
        fprintf(stderr, "Error reading title\n");
        return;
    }
    title[strcspn(title, "\n")] = '\0';

    printf("num_movies=");
    scanf("%d", &number_of_movies);
    getchar();

    int movies_ids[number_of_movies];
    for (int i = 0; i < number_of_movies; i++) {
        printf("movie_id[%d]=", i);
        scanf("%d", &movies_ids[i]);
        getchar();
    }

    char *message;
    char response[MAX_RESPONSE_SIZE];

    JSON_Value *json_value = json_value_init_object();
    JSON_Object *root_object = json_value_get_object(json_value);

    json_object_set_string(root_object, "title", title);

    char *serialized_string = json_serialize_to_string(json_value);
    if (serialized_string == NULL) {
        fprintf(stderr, "Error: Could not serialize JSON\n");
        json_value_free(json_value);
        return;
    }

    message = compute_post_request(host_ip, port, "/api/v1/tema/library/collections", serialized_string, session_cookie, token_JWT);

    json_free_serialized_string(serialized_string);
    json_value_free(json_value);

    int bytes_sent = send(sockfd, message, strlen(message), 0);
    if (bytes_sent < 0) {
        fprintf(stderr, "Error sending request to server\n");
        free(message);
        return;
    }

    int bytes_recv = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_recv < 0) {
        fprintf(stderr, "Error receiving response from server\n");
        free(message);
        return;
    }
    response[bytes_recv] = '\0';

    int error_code = check_error_header(response);
    if (error_code != 0) {
        compute_error_message(response);
        free(message);
        return;
    }

    char *json_start = strstr(response, "\r\n\r\n");
    if (json_start == NULL) {
        fprintf(stderr, "Error: Invalid response format\n");
        free(message);
        return;
    }
    json_start += 4;

    JSON_Value *json_response = json_parse_string(json_start);
    if (json_response == NULL) {
        fprintf(stderr, "Error: Could not parse JSON response\n");
        free(message);
        return;
    }
    JSON_Object *json_obj = json_value_get_object(json_response);

    const char *error_message = json_object_get_string(json_obj, "error");
    if (error_message != NULL) {
        printf("ERROR: %s\n", error_message);
        json_value_free(json_response);
        free(message);
        return;
    }

    int collection_id = (int)json_object_get_number(json_obj, "id");
    if (collection_id == 0) {
        fprintf(stderr, "Error: Could not get collection ID\n");
        json_value_free(json_response);
        free(message);
        return;
    }

    char *c_id = malloc(10);
    snprintf(c_id, 10, "%d", collection_id);
    c_id[strcspn(c_id, "\n")] = '\0';
    
    json_value_free(json_response);

    int success = 1;
    int rc = 0;
    for (int i = 0; i < number_of_movies; i++) {
        rc = handle_add_movie_to_collection(host_ip, sockfd, port, c_id, movies_ids[i], 0);
        if (rc != 0) {
            printf("ERROR: Eroare la adaugarea filmului in colectie\n");
            success = 0;
            break;
        }
    }

    if (success) {
        printf("SUCCESS: Colectie adaugata cu succes\n");
    }

    free(c_id);
    free(message);
}

// Function to get the information of a collection

void handle_get_collection(char *host_ip, int sockfd, char *port) {
    char collection_id[10];
    printf("id=");
    if (fgets(collection_id, sizeof(collection_id), stdin) == NULL) {
        fprintf(stderr, "Error reading collection ID\n");
        return;
    }
    collection_id[strcspn(collection_id, "\n")] = '\0';

    char *message;
    char response[MAX_RESPONSE_SIZE];

    char url[MAX_MESSAGE_SIZE];
    snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%s", collection_id);

    message = compute_get_request(host_ip, port, url, session_cookie, token_JWT);

    int bytes_sent = send(sockfd, message, strlen(message), 0);
    if (bytes_sent < 0) {
        fprintf(stderr, "Error sending request to server\n");
        free(message);
        return;
    }

    int bytes_recv = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_recv < 0) {
        fprintf(stderr, "Error receiving response from server\n");
        free(message);
        return;
    }
    response[bytes_recv] = '\0';

    int error_code = check_error_header(response);
    if (error_code != 0) {
        compute_error_message(response);
        free(message);
        return;
    }

    char *json_start = strstr(response, "\r\n\r\n");
    if (json_start == NULL) {
        fprintf(stderr, "Error: Invalid response format\n");
        free(message);
        return;
    }
    json_start += 4;

    JSON_Value *json_response = json_parse_string(json_start);
    if (json_response == NULL) {
        fprintf(stderr, "Error: Could not parse JSON response\n");
        free(message);
        return;
    }

    if (json_value_get_type(json_response) != JSONObject) {
        fprintf(stderr, "Error: Invalid JSON format\n");
        json_value_free(json_response);
        free(message);
        return;
    }

    JSON_Object *json_obj = json_value_get_object(json_response);
    const char *error_message = json_object_get_string(json_obj, "error");
    if (error_message != NULL) {
        printf("ERROR: %s\n", error_message);
        json_value_free(json_response);
        free(message);
        return;
    }

    const char *title = json_object_get_string(json_obj, "title");
    const char *owner = json_object_get_string(json_obj, "owner");

    printf("SUCCESS: Colectie gasita\n");
    printf("title: %s\n", title);
    printf("owner: %s\n", owner);

    JSON_Array *movies = json_object_get_array(json_obj, "movies");
    size_t count = json_array_get_count(movies);

    for (size_t i = 0; i < count; i++) {
        JSON_Object *movie = json_array_get_object(movies, i);
        const char *movie_title = json_object_get_string(movie, "title");
        const int movie_id = json_object_get_number(movie, "id");
        printf("#%d: %s\n", movie_id, movie_title);
    }

    json_value_free(json_response);
    free(message);
}

// Function to delete a collection

void handle_delete_collection(char *host_ip, int sockfd, char *port) {
    char collection_id[100];
    printf("id=");
    if (fgets(collection_id, sizeof(collection_id), stdin) == NULL) {
        fprintf(stderr, "Error reading collection ID\n");
        return;
    }
    collection_id[strcspn(collection_id, "\n")] = '\0';

    char *message;
    char response[MAX_RESPONSE_SIZE];

    char url[MAX_MESSAGE_SIZE];
    snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%s", collection_id);

    message = compute_delete_request(host_ip, port, url, NULL, session_cookie, token_JWT);

    int bytes_sent = send(sockfd, message, strlen(message), 0);
    if (bytes_sent < 0) {
        fprintf(stderr, "Error sending request to server\n");
        free(message);
        return;
    }

    int bytes_recv = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_recv < 0) {
        fprintf(stderr, "Error receiving response from server\n");
        free(message);
        return;
    }
    response[bytes_recv] = '\0';

    int error_code = check_error_header(response);
    if (error_code != 0) {
        compute_error_message(response);
        free(message);
        return;
    }

    char *json_start = strstr(response, "\r\n\r\n");
    if (json_start == NULL) {
        fprintf(stderr, "Error: Invalid response format\n");
        free(message);
        return;
    }
    json_start += 4;

    JSON_Value *json_response = json_parse_string(json_start);
    if (!json_response || json_value_get_type(json_response) != JSONObject) {
        fprintf(stderr, "Error: Invalid JSON format\n");
        free(message);
        return;
    }

    JSON_Object *json_obj = json_value_get_object(json_response);
    const char *error_message = json_object_get_string(json_obj, "error");

    if (error_message != NULL) {
        printf("ERROR: %s\n", error_message);
    } else {
        printf("SUCCESS: Colectie stearsa cu succes\n");
    }
    json_value_free(json_response);
    free(message);
}

// Function to delete a movie from a collection

void handle_delete_movie_from_collection(char *host_ip, int sockfd, char *port) {
    char collection_id[100];
    char movie_id[20];

    printf("collection_id=");
    if (fgets(collection_id, sizeof(collection_id), stdin) == NULL) {
        fprintf(stderr, "ERROR: Failed to read collection ID\n");
        return;
    }
    collection_id[strcspn(collection_id, "\n")] = '\0';

    printf("movie_id=");
    if (fgets(movie_id, sizeof(movie_id), stdin) == NULL) {
        fprintf(stderr, "ERROR: Failed to read movie ID\n");
        return;
    }
    movie_id[strcspn(movie_id, "\n")] = '\0';

    int movie_id_int = atoi(movie_id);
    if (movie_id_int == 0 && strcmp(movie_id, "0") != 0) {
        fprintf(stderr, "ERROR: Invalid movie ID\n");
        return;
    }

    char url[256];
    snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%s/movies/%d", collection_id, movie_id_int);

    char *message = compute_delete_request(host_ip, port, url, NULL, session_cookie, token_JWT);
    if (message == NULL) {
        fprintf(stderr, "ERROR: Failed to compute DELETE request\n");
        return;
    }

    int bytes_sent = send(sockfd, message, strlen(message), 0);
    if (bytes_sent < 0) {
        perror("ERROR: send");
        free(message);
        return;
    }

    char response[4096];
    int bytes_recv = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_recv < 0) {
        perror("ERROR: recv");
        free(message);
        return;
    }
    response[bytes_recv] = '\0';

    int error_code = check_error_header(response);
    if (error_code != 0) {
        compute_error_message(response);
        free(message);
        return;
    }

    char *json_start = strstr(response, "\r\n\r\n");
    if (json_start == NULL) {
        fprintf(stderr, "ERROR: Invalid response format\n");
        free(message);
        return;
    }
    json_start += 4;

    // Parse JSON response
    JSON_Value *json_response = json_parse_string(json_start);
    if (json_response == NULL) {
        fprintf(stderr, "ERROR: Could not parse JSON response\n");
        free(message);
        return;
    }

    JSON_Object *json_obj = json_value_get_object(json_response);
    const char *error_message = json_object_get_string(json_obj, "error");
    if (error_message != NULL) {
        printf("ERROR: %s\n", error_message);
        json_value_free(json_response);
        free(message);
        return;
    }

    printf("SUCCESS: Film sters din colectie\n");
    json_value_free(json_response);
    free(message);
}

int main(int argc, char *argv[])
{
    char *message;
    char *response;
    int sockfd;
    char *host_ip = "63.32.125.183";
    char *port = "8081";

    sockfd = open_connection(host_ip, atoi(port), AF_INET, SOCK_STREAM, 0);

    while (1) {
        char command[50];
        fgets(command, sizeof(command), stdin);

        // remove newline character from command
        command[strlen(command) - 1] = '\0';

        if (strcmp(command, "exit") == 0) {
            break;
        } else if (strcmp(command, "login_admin") == 0) {
            handle_login(host_ip, sockfd, port);
        } else if (strcmp(command, "add_user") == 0) {
            handle_add_user(host_ip, sockfd, port);
        } else if (strcmp(command, "get_users") == 0) {
            handle_get_users(host_ip, sockfd, port);
        } else if (strcmp(command, "delete_user") == 0) {
            handle_delete_user(host_ip, sockfd, port);
        } else if (strcmp(command, "login") == 0) {
            handle_login_user(host_ip, sockfd, port);
        } else if (strcmp(command, "logout_admin") == 0) {
            handle_logout_admin(host_ip, sockfd, port);
        } else if (strcmp(command, "get_access") == 0) {
            handle_get_access(host_ip, sockfd, port);
        } else if (strcmp(command, "logout") == 0) {
            handle_logout(host_ip, sockfd, port);
            if (token_JWT[0] != '\0') {
                token_JWT[0] = '\0';
            }
        } else if (strcmp(command, "get_movies") == 0) {
            handle_get_movies(host_ip, sockfd, port);
        } else if (strcmp(command, "get_movie") == 0) {
            handle_movie_info(host_ip, sockfd, port);
        } else if (strcmp(command, "add_movie") == 0) {
            handle_add_movie(host_ip, sockfd, port);
        } else if (strcmp(command, "delete_movie") == 0) {
            handle_delete_movie(host_ip, sockfd, port);
        } else if (strcmp(command, "update_movie") == 0) {
            handle_update_movie(host_ip, sockfd, port);
        } else if (strcmp(command, "get_collections") == 0) {
            handle_get_collections(host_ip, sockfd, port);
        } else if (strcmp(command, "add_collection") == 0) {
            handle_add_collection(host_ip, sockfd, port);
        } else if (strcmp(command, "add_movie_to_collection") == 0) {
            char collection_id[10];
            int movie_id;

            printf("collection_id=");
            if (fgets(collection_id, sizeof(collection_id), stdin) == NULL) {
                fprintf(stderr, "Error reading collection ID\n");
                break;
            }
            collection_id[strcspn(collection_id, "\n")] = '\0';

            printf("movie_id=");
            scanf("%d", &movie_id);
            getchar(); // consume the newline character

            int rc;
            rc = handle_add_movie_to_collection(host_ip, sockfd, port, collection_id, movie_id, 1);

            if (rc == 0) {
                printf("SUCCESS: Film adaugat in colectie\n");
            } else {
                printf("ERROR: Filmul nu a putut fi adaugat in colectie\n");
            }
        } else if (strcmp(command, "get_collection") == 0) {
            handle_get_collection(host_ip, sockfd, port);
        } else if (strcmp(command, "delete_collection") == 0) {
            handle_delete_collection(host_ip, sockfd, port);
        } else if (strcmp(command, "delete_movie_from_collection") == 0) {
            handle_delete_movie_from_collection(host_ip, sockfd, port);
        } else {
            fprintf(stderr, "Unknown command: %s\n", command);
        }
    }

    if (session_cookie != NULL) {
        free(session_cookie);
    }

    if (token_JWT != NULL) {
        free(token_JWT);
    }
    // free the allocated data at the end!
    close_connection(sockfd);

    return 0;
}
