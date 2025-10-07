#include<iostream>
#include<sys/stat.h>
#include<fcntl.h>
#include<unistd.h>
#include<cstring>
using namespace std;

#define PIPE_NAME "/tmp/r3-pipe"
#define BUFFER_SIZE 1024

int main() {
    // setting up pipe
    mkfifo(PIPE_NAME, 0666);

    int fd = open(PIPE_NAME, O_WRONLY);
    if(fd == -1) {
        perror("pipe open error");
        return 1;
    }

    cout << "Reporter r3 started, Type news and press enter" << endl;

    char buffer[BUFFER_SIZE];
    while(true) {
        cin.getline(buffer, BUFFER_SIZE);
        
        // writing to pipe
        write(fd, buffer, strlen(buffer) + 1);
    }

    // not reachable in current design
    close(fd);
    return 0;
}