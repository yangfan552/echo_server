#include "ThreadPool.h"
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

const int PORT = 8888;
const int BUFFER_SIZE = 1024;

void handleClient(int client_fd){
    std::cout << "Thread" << std::this_thread::get_id()
            <<" handling client fd" << client_fd << std::endl;
    char buffer[BUFFER_SIZE];
    while(true){
        memset(buffer,0,BUFFER_SIZE);
        ssize_t n = recv(client_fd,buffer,BUFFER_SIZE-1,0);
        if(n <= 0){
            if(n==0){
                std::cout << "Client" << client_fd << " disconnected." << std::endl;
            }
            else{
                perror("recv error");
            }
            break;
        }
        std::cout << "Received: " << buffer;
        ssize_t sent = send(client_fd,buffer,n,0);
        if(sent != n){
            perror("send error");
            break;
        }
    }
    close(client_fd);
}

int main(){
    unsigned int n_threads = std::thread::hardware_concurrency();
    ThreadPool pool(n_threads);
    std::cout << "Creating thread pool with " << n_threads << " threads." <<std::endl;
    int listen_fd = socket(AF_INET,SOCK_STREAM,0);
    if (listen_fd < 0){
        perror("socket");
        return 1;
    }

    int opt = 1;
    if(setsockopt(listen_fd,SOL_SOCKET,SO_REUSEADDR,&opt,sizeof(opt)) < 0){
        perror("setsockopt");
        close (listen_fd);
        return 1;
    }

    struct sockaddr_in server_addr;
    memset(&server_addr,0,sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if(bind(listen_fd,(struct sockaddr*)&server_addr,sizeof(server_addr)) < 0){
        perror("bind");
        close(listen_fd);
        return 1;
    }

    if(listen(listen_fd,128) < 0){
        perror("listen");
        close(listen_fd);
        return 1;
    }

    std::cout <<"Server is listening on port" << PORT << std::endl;

    while(true){
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(listen_fd,(struct sockaddr*)&client_addr,&client_len);
        if(client_fd < 0){
            perror("accept");
            continue;
        }
        char ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET,&client_addr.sin_addr,ip,INET_ADDRSTRLEN);
        std::cout << "New connection from " << ip << ":"
                  << ntohs(client_addr.sin_port) << " fd=" << client_fd << std::endl;
        
        pool.enqueue(handleClient,client_fd);
    }

    pool.shutdown();
    close(listen_fd);
    return 0;
}
