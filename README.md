

README

requests.c:

    Contine functii care computeaza un mesaj pe care il trimit catre server:
    - char *compute_get_request(char *host, char *port, char *url,
                            char *cookie, char *JWT_token) - mesaje de tip GET
    - char *compute_post_request(char *host, char *port, char *url, char *payload,
                            char *cookie, char *JWT_token) - mesaje de tip POST
    - char *compute_delete_request(char *host, char *port, char *url,
                            char *payload, char *cookie, char *JWT_token) - mesaje de tip DELETE

    Contine functii care verifica daca in raspunsul primit de la server contine un mesaj de eroare
    - void compute_error_message(char *response) -> printeaza la stdout mesajul primit de la server
    - int check_error_header(char *response) -> verifica daca in header-ul raspunsului primit de la server
        contine un mesaj de eroare, functia returneaza -1 daca contine un mesaj de eroare

requests.h:

    Contine prototipurile functiilor din requests.c
    - char *compute_get_request(char *host, char *url, char *port,
                            char *cookies, char *JWT_token)
    - char *compute_post_request(char *host, char *port, char *url, char *payload,
                            char* cookies, char *JWT_token)
    - char *compute_delete_request(char *host, char *port, char *url,
                            char *payload, char *cookies, char *JWT_token)
    - void compute_error_message(char *response)
    - int check_error_header(char *response)

    Contine informatiile necesare pentru a face request-uri catre server
    - "#define" BUFLEN 1024
    - "#define" LINELEN 256

    Contine si informatiile necesare pentru a intelege fiecare functie din client.c

helpers.c:

        Il folosesc pentru a crea conexiunea catre server, pentru a inchide conexiunea si pentru
    computarea mesajelor de tip JSON, pe care le voi trimite catre server

parson.c / parson.h:

        Folosesc libraria parson.c / parson.h pentru a crea stringuri sub format JSON, pe care ulterior le voi trimite catre server
        Apelez functiile din acest modul pentru a filtra mesajul primit de la server
        Am ales aceasta librarie fiindca ea se ocupa cu prelucrarea mesajelor de tip JSON

client.c:

        Am pus toate functiile care se ocupa de comenzile primite de la tastatura clientului
        Aceste functii trimit catre server mesaje de tip JSON si verifica daca mesajul receptat de la server este un mesaj de eroare sau de succes
        Apelez functiile din request care imi computeaza un mesaj, pe care ulterior il trimit serverului
        In fiecare functie verific tipul de eroare primit si printez la stdout eroarea primita, daca exista
        
        int main():
          Deschid conexiunea catre server
          Intr-un while, astept sa primesc de la tastatura o comanda, iar in functie de comanda primita, tratez situatia

        "exit" -> se inchide while-ul, dau free la variabilele care ocupau memoria si se inchide programul
        "login_admin" -> deschide o noua sesiune pentru admin user, verific daca credentialele trimise de la client sunt cele potrivite
        "add_user" -> cu perminiune de admin (verific asta prin session cookie), adaug o noua persoana ca user al adminului
        "get_users" -> ca admin, ii cer serverului sa-mi trimita lista de clienti/useri abonati la admin
        "delete_users" -> sterge un user abonat la admin din lista de clienti
        "login" -> functie dedicata unui utilizator pentru a se conecta la un admin existent
        "logout_admin" -> admin se deconecteaza de la server, se sterg toate cookie-urile stocate pana in acel moment
        "get_access" -> un utilizator ii cere adminului permisiunea de a accesa colectia de filme
                     -> server-ul ii trimite ca raspuns un token JWT pe care utilizatorul il va folosi la urmatoarele cereri
        "logout" -> un client se deconecteaza de la server si se sterg: session cookie-ul si JWT token
        "get_movies" -> returneaza lista de filme pe care le detine un admin
        "get_movie" -> returneaza detalii despre un film detinut de un admin
        "add_movie" -> adauga un film in lista de filme al unui admin
        "delete_movie" -> scoate un film din lista de filme detinute de administrator
        "update_movie" -> modifica datele aferente unui film existent in colectie
        "get_collections" -> returneaza colectia colectiilor, afiseaza fiecare colectie in parte
        "add_collection" -> adauga o colectie, care contine un numar n de filme, in colectia mare
        "add_movie_to_collection" -> se adauga un nou film intr-o colectie deja exitenta de filme
        "get_collection" -> returneaza o colectie impreuna cu toate filmele stocate
        "delete_collection" -> sterge o colectie din lista de colectii al unui admin
        "delete_movie_from_collection" -> sterge un film din lista unei colectii
