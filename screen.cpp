#include<iostream>
#include<mqueue.h>
using namespace std;

#define BUFFER_SIZE 1024
#define SCRN_QUEUE "/screen_queue"

int main() {
    mqd_t s_mq = mq_open(SCRN_QUEUE, O_RDONLY);
    if(s_mq == (mqd_t)-1) {
        perror("message queue open error");
        return 1;
    }

    cout << "Screen started, waiting for news from readers..." << endl;

    char buffer[BUFFER_SIZE];
    while(true) {
        int bytesRead = mq_receive(s_mq, buffer, BUFFER_SIZE, NULL);
        if(bytesRead >= 0) {
            buffer[bytesRead] = '\0';
            cout << "Screen received news: " << buffer << endl;
        } else {
            perror("mq_receive error");
            return 1;
        }
    }

    // not reachable in current design
    mq_close(s_mq);
    return 0;
}