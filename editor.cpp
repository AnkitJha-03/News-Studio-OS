#include<iostream>
#include<sys/stat.h>
#include<fcntl.h>
#include<signal.h>
#include<poll.h>
#include<sys/mman.h>
#include<unistd.h>
#include<cstring>

#include<mqueue.h>
#include<semaphore.h>
using namespace std;
    
#define BUFFER_SIZE 1024
#define RD_QUEUE "/news_queue"
#define SCRN_QUEUE "/screen_queue"
#define SEM1_NAME "sem_reader1"
#define SEM2_NAME "sem_reader2"

#define EDITOR_PID_SHM "/editor_pid_shm"
#define SHM_NAME "/ads_shm"
#define MAX_ADS 100
struct Ad {
    int display_ad;
    char ads[MAX_ADS][BUFFER_SIZE];
};

int main() {
    const int reporterCount = 3;
    const char *reporters[] = {"/tmp/r1-pipe", "/tmp/r2-pipe", "/tmp/r3-pipe"};
    int fds[reporterCount];

    // -- creating and opening pipes
    for(int i = 0; i < reporterCount; i++) {
        // unlink old pipe if exists
        if (unlink(reporters[i]) == 0) {
            cout << "Old pipe " << reporters[i] << " removed.\n";
        } else {
            if (errno != ENOENT) // ignore "file not found" error
                perror("unlink error");
        }

        if(mkfifo(reporters[i], 0666) == -1) {
            perror("mkfifo error");
            return 1;
        }

        fds[i] = open(reporters[i], O_RDONLY | O_NONBLOCK);
        if(fds[i] == -1) {
            perror("pipe open error");
            return 1;
        }
    }

    // -- setting up message queue
    struct mq_attr attr;
    attr.mq_flags = 0;
    attr.mq_maxmsg = 10;
    attr.mq_msgsize = BUFFER_SIZE;
    attr.mq_curmsgs = 0;

    // Unlink old queues if they exist
    mq_unlink(RD_QUEUE);
    mq_unlink(SCRN_QUEUE);

    mqd_t r_mq = mq_open(RD_QUEUE, O_CREAT | O_WRONLY, 0666, &attr);
    static mqd_t s_mq = mq_open(SCRN_QUEUE, O_CREAT | O_WRONLY, 0666, &attr);
    if(r_mq == (mqd_t)-1 || s_mq == (mqd_t)-1) {
        perror("message queue open error");
        return 1;
    }

    // -- setting up semaphores for readers
    sem_unlink("sem_reader1");
    sem_unlink("sem_reader2");

    sem_t *sem1 = sem_open(SEM1_NAME, O_CREAT, 0666, 1);
    sem_t *sem2 = sem_open(SEM2_NAME, O_CREAT, 0666, 0);

    // -- setting up shared memory to send pid to advertiser
    int editor_shm_fd = shm_open(EDITOR_PID_SHM, O_CREAT | O_RDWR, 0666);
    if(editor_shm_fd == -1) {
        perror("shared memory open error");
        return 1;
    }

    ftruncate(editor_shm_fd, sizeof(pid_t));
    pid_t *editor_pid = (pid_t*)mmap(0, sizeof(pid_t), PROT_WRITE, MAP_SHARED, editor_shm_fd, 0);
    if(editor_pid == MAP_FAILED) {
        perror("mmap error1");
        return 1;
    }
    *editor_pid = getpid();

    // -- setting up shared memory for ads
    int shm_fd = shm_open(SHM_NAME, O_CREAT | O_RDONLY, 0666);
    if(shm_fd == -1) {
        perror("shared memory open error");
        return 1;
    }

    static Ad *ad = (Ad*)mmap(0, sizeof(Ad), PROT_READ, MAP_SHARED, shm_fd, 0);
    if(ad == MAP_FAILED) {
        perror("mmap error");
        return 1;
    }

    // -- setting up signal handler for ads
    auto adHandler = [](int signum) {
        if(signum == SIGUSR1) {
            cout << "Ad sent to screen: " << ad->ads[ad->display_ad] << endl;
            mq_send(s_mq, ad->ads[ad->display_ad], strlen(ad->ads[ad->display_ad])+1, 10);
        }
    };
    signal(SIGUSR1, adHandler);

    // -- setting up polls
    struct pollfd pfds[reporterCount];
    for(int i = 0; i < reporterCount; i++) {
        pfds[i].fd = fds[i];
        pfds[i].events = POLLIN;
    }

    cout << "Editor started, waiting for news from reporters..." << endl;

    char buffer[BUFFER_SIZE];
    while(true) {
        // polling for data
        int pollCount = poll(pfds, reporterCount, -1);
        if(pollCount == -1) {
            if(errno == EINTR) continue; // interrupted by signal
            perror("poll error");
            return 1;
        }

        if(pollCount > 0) {
            for(int i = 0; i < reporterCount; i++) {
                // checking if data is available to read
                if(pfds[i].revents & POLLIN) {
                    int bytesRead = read(pfds[i].fd, buffer, BUFFER_SIZE-1);
                    if(bytesRead > 0) {
                        buffer[bytesRead] = '\0';
                        cout << "News received to editor: " << buffer << endl;
                        
                        // sending to message queue
                        if(mq_send(r_mq, buffer, strlen(buffer)+1, 0) == -1) {
                            perror("mq_send failed");
                        }
                    }
                }
            }
        }
    }

    // -- not reachable in current design
    for(int i = 0; i < reporterCount; i++) close(fds[i]);
    mq_close(r_mq);
    mq_unlink("/news_queue");
    mq_close(s_mq);
    mq_unlink("/screen_queue");
    sem_close(sem1);
    sem_unlink(SEM1_NAME);
    sem_close(sem2);
    sem_unlink(SEM2_NAME);
    shm_unlink(SHM_NAME);
    return 0;
}