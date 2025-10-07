#include<iostream>
#include<sys/mman.h>
#include<fcntl.h>
#include<signal.h>
using namespace std;

#define TOTAL_ADS 100
#define BUFFER_SIZE 1024
#define EDITOR_PID_SHM "/editor_pid_shm"
#define SHM_NAME "/ads_shm"
struct Ad {
    int display_ad;
    char ads[TOTAL_ADS][BUFFER_SIZE];
};

int main() {
    // getting editor pid from shared memory
    int editor_shm_fd = shm_open(EDITOR_PID_SHM, O_RDONLY, 0666);
    if(editor_shm_fd == -1) {
        perror("shared memory open error");
        return 1;
    }
    pid_t *editor_pid = (pid_t*)mmap(0, sizeof(pid_t), PROT_READ, MAP_SHARED, editor_shm_fd, 0);
    if(editor_pid == MAP_FAILED) {
        perror("mmap error");
        return 1;
    }

    // setting up shared memory for ads
    int shm_fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);
    if(shm_fd == -1) {
        perror("shared memory open error");
        return 1;
    }

    ftruncate(shm_fd, sizeof(Ad));
    Ad *ad = (Ad*)mmap(0, sizeof(Ad), PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if(ad == MAP_FAILED) {
        perror("mmap error");
        return 1;
    }

    // initializing ads
    ad->display_ad = 0;
    for(int i = 0; i < TOTAL_ADS; i++) {
        snprintf(ad->ads[i], BUFFER_SIZE, "This is ad number %d", i+1);
    }

    cout << "Advertiser started, Type ads and press enter" << endl;

    int choice;
    while(true) {
        cout << "Type ad number (1-" << TOTAL_ADS << ") to send to editor ";
        cin >> choice;
        if(choice < 1 || choice > TOTAL_ADS) {
            cout << "Invalid ad number, retry!." << endl;
            continue;
        }

        // updating ad in shared memory and notifying editor
        ad->display_ad = choice - 1;
        kill(*editor_pid, SIGUSR1);
        cout << "Ad " << choice << " sent to editor." << endl;
    }

    return 0;
}