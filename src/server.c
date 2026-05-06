#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <stdio.h>
#include <pthread.h>
#include <regex.h>

#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
#define BUFFER_SIZE 1024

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
    
        if (regexec){

        }
    
    }
}

int main (int argc , char argv[] )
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
    
        if ((*client_fd = accept(tcp_socket , (struct sockaddr *)&client_addr , &client_addr_len)) < 0) 
        {
            perror("error in accepting request");
            continue;

            //thread
            pthread_t thread_id;
            pthread_create(&thread_id, NULL , client_handler , (void * ) client_fd);
            pthread_detach(thread_id);
        }
   

    
    }
}