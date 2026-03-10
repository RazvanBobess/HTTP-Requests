#include <stdlib.h>     /* exit, atoi, malloc, free */
#include <stdio.h>
#include <unistd.h>     /* read, write, close */
#include <string.h>     /* memcpy, memset */
#include <sys/socket.h> /* socket, connect */
#include <netinet/in.h> /* struct sockaddr_in, struct sockaddr */
#include <netdb.h>      /* struct hostent, gethostbyname */
#include <arpa/inet.h>
#include "helpers.h"
#include "parson.h"
#include "requests.h"

char *compute_get_request(char *host, char *port, char *url,
                            char *cookie, char *JWT_token)
{
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));

    // Step 1: write the method name, URL, request params (if any) and protocol type
    
    sprintf(line, "GET %s HTTP/1.1", url);
    compute_message(message, line);

    // Step 2: add the host

    sprintf(line, "Host: %s:%s", host, port);
    compute_message(message, line);

    // Step 3 (optional): add headers and/or cookies, according to the protocol format
    if (cookie != NULL) {
        sprintf(line, "Cookie: session=%s", cookie);
        compute_message(message, line);
    }

    if (JWT_token != NULL) {
        sprintf(line, "Authorization: Bearer %s", JWT_token);
        compute_message(message, line);
    }

    // Step 4: add final new line
    compute_message(message, "");
    return message;
}

char *compute_post_request(char *host, char *port, char *url, char *payload,
                            char *cookie, char *JWT_token)
{
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));

    // Step 1: write the method name, URL and protocol type
    sprintf(line, "POST %s HTTP/1.1", url);
    compute_message(message, line);
    
    // Step 2: add the host

    sprintf(line, "Host: %s:%s", host, port);
    compute_message(message, line);

    /* Step 3: add necessary headers (Content-Type and Content-Length are mandatory)
            in order to write Content-Length you must first compute the message size
    */

    // Step 3.1: add Content-Type
    sprintf(line, "Content-Type: application/json");
    compute_message(message, line);

    sprintf(line, "Content-Length: %lu", strlen(payload));
    compute_message(message, line);

    sprintf(line, "Connection: keep-alive");
    compute_message(message, line);

    // Step 4 (optional): add cookies
    if (cookie != NULL) {
        sprintf(line, "Cookie: session=%s", cookie);
        compute_message(message, line);
    }

    // Step 4.1 (optional): add JWT token
    if (JWT_token != NULL) {
        sprintf(line, "Authorization: Bearer %s", JWT_token);
        compute_message(message, line);
    }

    // Step 5: add new line at end of header

    compute_message(message, "");

    // Step 6: add the actual payload data
    memset(line, 0, LINELEN);
    strcat(message, payload);

    free(line);
    return message;
}

char *compute_delete_request(char *host, char *port, char *url,
                            char *payload, char *cookie, char *JWT_token)
{

    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));
    int size_payload;

    if (payload != NULL) {
        size_payload = strlen(payload);
    } else {
        size_payload = 0;
    }
    
    // Step 1: write the method name, URL and protocol type
    sprintf(line, "DELETE %s HTTP/1.1", url);
    compute_message(message, line);
    
    // Step 2: add the host

    sprintf(line, "Host: %s:%s", host, port);
    compute_message(message, line);

    // Step 3.1: add Content-Type

    if (size_payload > 0) {
        sprintf(line, "Content-Type: application/json");
        compute_message(message, line);
    }

    if (size_payload > 0) {
        sprintf(line, "Content-Length: %lu", strlen(payload));
        compute_message(message, line);
    }

    sprintf(line, "Connection: keep-alive");
    compute_message(message, line);

    // Step 4 (optional): add cookies
    if (cookie != NULL) {
        sprintf(line, "Cookie: session=%s", cookie);
        compute_message(message, line);
    }

    // Step 4.1 (optional): add JWT token
    if (JWT_token != NULL) {
        sprintf(line, "Authorization: Bearer %s", JWT_token);
        compute_message(message, line);
    }

    // Step 5: add new line at end of header

    compute_message(message, "");

    // Step 6: add the actual payload data

    memset(line, 0, LINELEN);
    if (size_payload > 0) {
        strcat(message, payload);
    }
    free(line);
    return message;

}

void compute_error_message(char *response) {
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
                printf("ERROR: Unknown error occurred\n");
            }
            json_value_free(json_response);
        } else {
            printf("ERROR: Could not parse JSON response\n");
        }
    }
}

int check_error_header(char *response) {
    if (strstr(response, "HTTP/1.1 400 Bad Request")) {
        printf("ERROR: 400 Bad Request\n");
        return -1;
    } else if (strstr(response, "HTTP/1.1 401 Unauthorized")) {
        printf("ERROR: 401 Unauthorized\n");
        return -1;
    } else if (strstr(response, "HTTP/1.1 403 Forbidden")) {
        printf("ERROR: 403 Forbidden\n");
        return -1;
    } else if (strstr(response, "HTTP/1.1 404 Not Found")) {
        printf("ERROR: 404 Not Found\n");
        return -1;
    } else if (strstr(response, "HTTP/1.1 500 Internal Server Error")) {
        printf("ERROR: 500 Internal Server Error\n");
        return -1;
    } else if (strstr(response, "HTTP/1.1 502 Bad Gateway")) {
        printf("ERROR: 502 Bad Gateway\n");
        return -1;
    } else if (strstr(response, "HTTP/1.1 503 Service Unavailable")) {
        printf("ERROR: 503 Service Unavailable\n");
        return -1;
    } else if (strstr(response, "HTTP/1.1 504 Gateway Timeout")) {
        printf("ERROR: 504 Gateway Timeout\n");
        return -1;
    }
    return 0;
}