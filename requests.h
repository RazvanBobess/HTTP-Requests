#ifndef _REQUESTS_
#define _REQUESTS_

#define MAX_COOKIE_SIZE 100
#define USERNAME_PASSWORD_SIZE 100
#define MAX_MESSAGE_SIZE 1024
#define MAX_RESPONSE_SIZE 4096
#define SHORT_MOVIE_SIZE 100
#define DESCRIPTION_SIZE 1024

// computes and returns a GET request string (query_params
// and cookies can be set to NULL if not needed)
char *compute_get_request(char *host, char *url, char *port,
							char *cookies, char *JWT_token);

// computes and returns a POST request string (cookies can be NULL if not needed)
char *compute_post_request(char *host, char *port, char *url, char *payload,
							char* cookies, char *JWT_token);

// computes and returns a DELETE request string (cookies can be NULL if not needed)
char *compute_delete_request(char *host, char *port, char *url,
							char *payload, char *cookies, char *JWT_token);

// compute error message
void compute_error_message(char *response);

// check if the response header contains an error
int check_error_header(char *response);

/*
	void handle_login(char *host_ip, int sockfd, char *port)
	- handles the login process
	- requests the credentials of the admin user: username and password
	- sends the login request to the server
	- receives the response from the server, cookie format
	- sets the session cookie
*/

/*
	void handle_add_user(char *host_ip, int sockfd, char *port)
	- handles the add user process
	- server requests the credentials of the user to be added: username and password
	- sends the add user request to the server
	- receives the response from the server
	- checks if the user adding a client is the admin
	- checks for errors in the response, if occurs
*/

/*
	void handle_get_users(char *host_ip, int sockfd, char *port)
	- handles the get users process
	- sends the get users request to the server
	- receives the response from the server

	- checks for errors in the response, if occurs
	- checks if the user is admin, the one requesting the list
	- prints the list of users
	- prints their ids and usernames
*/

/*
	void handle_delete_user(char *host_ip, int sockfd, char *port)
	- handles the delete user process
	- requests the username of the user to be deleted
	- sends the delete user request to the server
	- receives the response from the server

	- checks for errors in the response, if occurs
	- checks if the user is admin, the one requesting the deletion
*/

/*
	void handle_logout_admin(char *host_ip, int sockfd, char *port)
	- handles the logout admin process
	- sends the logout admin request to the server
	- checks if credentials are correct

	- receives the response from the server
	- checks for errors in the response, if occurs
*/

/*
	void handle_login_user(char *host_ip, int sockfd, char *port)
	- handles the login user process
	- the server requests the credentials of the user: admin_username,
	  username and password
	- sends the login user request to the server

	- receives the response from the server, cookie format
	- sets the session cookie
*/

/*
	void handle_get_access(char *host_ip, int sockfd, char *port)
	- handles the get access process
	- a user requests access to the server
	- sends the get access request to the server, receives a JWT token

	- checks for errors in the response, if occurs
	- sets the JWT token
*/

/*
	void handle_logout(char *host_ip, int sockfd, char *port)
	- handles the logout process
	- sends the logout request to the server
	- receives the response from the server

	- checks for errors in the response, if occurs
	- sets the JWT token to NULL and the session cookie to NULL
*/

/*
	void handle_get_movies(char *host_ip, int sockfd, char *port)
	- handles the get movies process
	- sends the get movies request to the server
	- receives the response from the server

	- checks for errors in the response, if occurs
	- prints the list of movies of the user
*/

/*
	void handle_movie_info(char *host_ip, int sockfd, char *port)
	- handles the movie info process
	- sends the movie info request to the server
	- receives the response from the server

	- checks for errors in the response, if occurs
	- prints the movie info
*/

/*
	void  handle_add_movie(char *host_ip, int sockfd, char *port)
	- server requests the movie info
	- title, year, description and rating
	- sends the add movie request to the server

	- receives the response from the server
	- checks for errors in the response, if occurs
*/

/*
	void handle_delete_movie(char *host_ip, int sockfd, char *port)
	- handles the delete movie process
	- server requests the movie id
	- sends the delete movie request to the server

	- receives the response from the server
	- checks for errors in the response, if occurs
*/

/*
	void handle_update_movie(char *host_ip, int sockfd, char *port)
	- handles the update movie process
	- server requests the movie id, and other data, to be changed for a movie
	- title, year, description and rating
	- sends the update movie request to the server

	- receives the response from the server
	- checks for errors in the response, if occurs
*/

/*
	void handle_get_collections(char *host_ip, int sockfd, char *port)
	- handles the get collections process
	- sends the get collections request to the server
	- receives the response from the server

	- checks for errors in the response, if occurs
	- checks for correct credentials, JWT token and session cookie
	- prints the list of collections of the user, if there are any
*/

/*
	int handle_add_movie_to_collection(char *host_ip, int sockfd, char *port, char *collection_id, int movie_id, int check1)
	- check1 = 1 if I want to print the succes/error message to the output (server doesn't like multiple prints)
	- check1 = 0 if I don't want to print the succes/error message to the output

	- This function handles the add movie to collection process and it is called in handle_add_collection to add multiple movies
	to a specific collection

	- server requests the collection id and movie id
	- sends the add movie to collection request to the server
	- receives the response from the server
	- checks for errors in the response, if occurs
	- checks for correct credentials, JWT token and session cookie
*/

/*
	void handle_add_collection(char *host_ip, int sockfd, char *port)
	- calls the function handle_add_movie_to_collection, which handles the add movie to collection process

	- handles the add collection process
	- server requests the collection name
	- sends the add collection request to the server
	- receives the response from the server
	- checks for errors in the response, if occurs
	
	- checks for correct credentials, JWT token and session cookie
*/

/*
	void handle_get_collection(char *host_ip, int sockfd, char *port)
	- handles the get collection process
	- server requests the collection id

	- sends the get collection request to the server
	- receives the response from the server
	- checks for errors in the response, if occurs

	- prints the collection info, with the movies stored in it
*/

/*
	void handle_delete_collection(char *host_ip, int sockfd, char *port)
	- handles the delete collection process
	- server requests the collection id

	(it doesn't delete the movies from the collection, just the collection itself)

	- sends the delete collection request to the server
	- receives the response from the server
	- checks for errors in the response, if occurs
*/

/*
	void handle_delete_movie_from_collection(char *host_ip, int sockfd, char *port)
	- handles the delete movie from collection process
	- server requests the collection id and movie id

	(it doesn't delete the movie from the server, just from the collection)

	- sends the delete movie from collection request to the server
	- receives the response from the server
	- checks for errors in the response, if occurs
*/

#endif
