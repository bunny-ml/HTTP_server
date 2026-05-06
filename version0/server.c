#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <stdio.h>
#include <pthread.h>
#include <regex.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/types.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <dirent.h>
#include <ctype.h>

#define EXIT_FAILURE 1
#define BUFFER_SIZE 1024
void http_response_builder(const char *file_name, const char *file_extenstion, char *response, size_t *response_len);

const char *get_file_extenstion(const char *file_name)
{
    const char *dot = strrchr(file_name, '.');
    if (!dot || dot == file_name)
    {
        return "";
    }
    return dot +1;
}

const char *get_mime_type(const char *file_extenstion)
{
    if (strcasecmp(file_extenstion, "html") == 0 || strcasecmp(file_extenstion, "html") == 0)
    {
        return "text/html";
    }
    else if (strcasecmp(file_extenstion, "txt") == 0) {
        return "text/plain";
    } else if (strcasecmp(file_extenstion, "jpg") == 0 || strcasecmp(file_extenstion, "jpeg") == 0) {
        return "image/jpeg";
    } else if (strcasecmp(file_extenstion, "png") == 0) {
        return "image/png";
    } else {
        return "application/octet-stream";
    }
}

bool case_insensitive_compare(const char *s1, const char *s2) 
{
    while (*s1 && *s2) {
        if (tolower((unsigned char)*s1) != tolower((unsigned char)*s2)) {
            return false;
        }
        s1++;
        s2++;
    }
    return *s1 == *s2;
}

char *get_file_case_insensitive(const char *file_name) {
    DIR *dir = opendir(".");
    if (dir == NULL) {
        perror("opendir");
        return NULL;
    }

    struct dirent *entry;
    char *found_file_name = NULL;
    while ((entry = readdir(dir)) != NULL) {
        if (case_insensitive_compare(entry->d_name, file_name)) {
            found_file_name = entry->d_name;
            break;
        }
    }

    closedir(dir);
    return found_file_name;
}

char *url_decode(const char *src) {
    size_t src_len = strlen(src);
    char *decoded = malloc(src_len + 1);
    size_t decoded_len = 0;

    // decode %2x to hex
    for (size_t i = 0; i < src_len; i++) {
        if (src[i] == '%' && i + 2 < src_len) {
            int hex_val;
            sscanf(src + i + 1, "%2x", &hex_val);
            decoded[decoded_len++] = hex_val;
            i += 2;
        } else {
            decoded[decoded_len++] = src[i];
        }
    }

    // add null terminator
    decoded[decoded_len] = '\0';
    return decoded;
}

// handle client fuction 
void *client_handler(void *arg)
{
    int client_fd = (*(int *)arg);
    char *buffer = (char* )malloc(BUFFER_SIZE * sizeof(char));
    ssize_t bytes_recived = recv(client_fd , buffer, BUFFER_SIZE, 0);
    
    if (bytes_recived > 0)
    {
        regex_t regex;
        regcomp(&regex , "GET /([^ ]*) HTTP/1", REG_EXTENDED);
        regmatch_t matches[2];

    
        if (regexec(&regex, buffer, 2 , matches, 0 ) == 0 ){
            buffer[matches[1].rm_eo] = '\0';
            const char *url_encoded_file_name = buffer + matches[1].rm_so;
            char *file_name = url_decode(url_encoded_file_name);

            if (strlen(file_name) == 0) 
            {
            free(file_name); 
            file_name = strdup("main.html"); // default
            }

            char file_extenstion[32];
            strcpy(file_extenstion , get_file_extenstion(file_name));

            char *response = (char *)malloc(BUFFER_SIZE * 2 * sizeof(char));
            size_t response_len;
            http_response_builder(file_name, file_extenstion, response , &response_len);

            printf("Requested file: [%s]\n", file_name);
            send(client_fd, response , response_len, 0 );
            free(response);
            free(file_name);


        }
        regfree(&regex);
    }
    close(client_fd);
    free(arg);
    free(buffer);
    return NULL;
}

void http_response_builder(const char *file_name , const char *file_extenstion , char *response , size_t *response_len)
{
    const char *mime_type = get_mime_type(file_extenstion);
    char *header = (char *)malloc(BUFFER_SIZE * sizeof(char));
    snprintf(header, BUFFER_SIZE, "HTTP/1.1 200 OK\r\n"
                                    "Content-Type: %s\r\n"
                                    "\r\n",
                                    mime_type);

    int file_fd = open(file_name, O_RDONLY);
    if (file_fd == -1) {
        snprintf(response, BUFFER_SIZE, "HTTP/1.1 404 NOT FOUND\r\n"
                                        "Content-Type: text/plain\r\n"
                                        "\r\n"
                                        "404 Not Found");
        *response_len = strlen(response);
        return;
    }

    struct stat file_stat;
    fstat(file_fd, &file_stat);
    off_t file_size = file_stat.st_size;

    *response_len =0;
    memcpy(response , header , strlen(header));
    *response_len += strlen(header);

    size_t bytes_read;
    while ((bytes_read = read(file_fd, response + *response_len , BUFFER_SIZE - *response_len)) > 0 )
    {
        *response_len += bytes_read;
    }
    free(header);
    close(file_fd);

}



int main (int argc , char *argv[] )
{

    // tcp socket
    int tcp_socket = socket( AF_INET, SOCK_STREAM, 0);

    // for errors 
    if (tcp_socket < 0)
    {
        perror("error in tcp socket");
        exit(EXIT_FAILURE);
    }


    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port =  htons(8000); //port

    int opt = 1;
    if (setsockopt(tcp_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) 
    {
    perror("setsockopt(SO_REUSEADDR) failed");
    exit(EXIT_FAILURE);
    }

    // bind 
    if (bind(tcp_socket , (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        perror("error in bind");
        exit(EXIT_FAILURE);
    }

    //listen
    if (listen(tcp_socket, 32) < 0) 
    {
        perror("ERROR IN LISTENING..");
        exit(EXIT_FAILURE);
    }
    

    // client 
   while (1)
   {
    struct sockaddr_in client_addr;
    socklen_t client_addr_len = sizeof(client_addr);
    int *client_fd = malloc(sizeof(int));
    
    *client_fd = accept(tcp_socket , (struct sockaddr *)&client_addr , &client_addr_len);
        if (*client_fd <0) 
        {
            perror("error in accepting request");
            free(client_fd);
            continue;
        }

            //thread
            pthread_t thread_id;
            pthread_create(&thread_id, NULL , client_handler , (void * ) client_fd);
            pthread_detach(thread_id);
         
    }
}