#include<iostream>
#include<mqueue.h>
#include<semaphore.h>
#include<cstring>
using namespace std;

#define BUFFER_SIZE 1024
#define RD_QUEUE "/news_queue"
#define SCRN_QUEUE "/screen_queue"
#define SEM1_NAME "sem_reader1"
#define SEM2_NAME "sem_reader2"

int main() {
    // opening message queue
    mqd_t r_mq = mq_open(RD_QUEUE, O_RDONLY);
    mqd_t s_mq = mq_open(SCRN_QUEUE, O_WRONLY);
    if(r_mq == (mqd_t)-1 || s_mq == (mqd_t)-1) {
        perror("message queue open error");
        return 1;
    }

    // opening semaphores
    sem_t *sem1 = sem_open(SEM1_NAME, 0);
    sem_t *sem2 = sem_open(SEM2_NAME, 0);

    cout << "Reader-1 started, waiting for news from editor..." << endl;

    char buffer[BUFFER_SIZE];
    while(true) {
        sem_wait(sem1); // wait for semaphore 1
        // reading from message queue
        int bytesRead = mq_receive(r_mq, buffer, BUFFER_SIZE, NULL);
        if(bytesRead >= 0) {
            buffer[bytesRead] = '\0';
            cout << "Reader-1 received news: " << buffer << endl;
            // forwarding to screen queue
            if(mq_send(s_mq, buffer, strlen(buffer)+1, 0) == -1) {
                perror("mq_send to screen failed");
            }
        } else {
            perror("mq_receive error");
            return 1;
        }
        sem_post(sem2); // signal semaphore 2
    }

    // not reachable in current design
    mq_close(r_mq);
    mq_close(s_mq);
    sem_close(sem1);
    sem_close(sem2);
    return 0;
}