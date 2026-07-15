/* BASELINE RECEIVER (C) — naive on purpose. Rewrite it (C, C++, Go, or Rust).
 *
 * Ports (all 127.0.0.1):
 *   bind 47002  <- media from your sender, via the hostile relay
 *   send 47020  -> harness player. MUST be: 4-byte big-endian seq +
 *                  160-byte payload. Frame i counts only if it arrives
 *                  BEFORE its deadline t0 + DELAY_MS + i*20ms.
 *   send 47003  -> feedback to your sender, via the relay (optional)
 *
 * This baseline forwards whatever arrives straight to the player: lost
 * frames stay lost, late frames stay late, duplicates are re-sent
 * harmlessly. All yours to fix — jitter buffer, reordering, recovery.
 *
 * Env vars available: T0, DURATION_S, DELAY_MS. Harness kills the process
 * at run end; a forever-loop is fine.
 */
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <time.h>

#define JITTER_BUFFER_SIZE 256
unsigned char jitter_buffer[JITTER_BUFFER_SIZE][164];
int frame_status[JITTER_BUFFER_SIZE] = {0};

int main(void){
    int in_fd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in in_addr ={0};
    in_addr.sin_family = AF_INET;
    in_addr.sin_port = htons(47002);
    in_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (bind(in_fd, (struct sockaddr *)&in_addr, sizeof in_addr) < 0){
        perror("bind 47002");
        return 1;
    }

    struct timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = 1000;
    setsockopt(in_fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    int out_fd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in player ={0};
    player.sin_family = AF_INET;
    player.sin_port = htons(47020);
    player.sin_addr.s_addr = inet_addr("127.0.0.1");

    unsigned char bundle[164 * 4];
    unsigned long playout_seq = 0;

    double t0 = atof(getenv("T0"));

    for (;;){
        ssize_t n = recvfrom(in_fd, bundle, sizeof(bundle), 0, NULL, NULL);
        if (n > 0){
            for (int i = 0; i < n / 164; ++i){
                unsigned char* frame = bundle + i * 164;
                uint32_t seq_be;
                memcpy(&seq_be, frame, 4);
                unsigned long seq = ntohl(seq_be);

                int buffer_idx = seq % JITTER_BUFFER_SIZE;
                if (!frame_status[buffer_idx]){
                    memcpy(jitter_buffer[buffer_idx], frame, 164);
                    frame_status[buffer_idx] = 1;
                }
            }
        }

        struct timeval tv_now;
        gettimeofday(&tv_now, NULL);
        double now = tv_now.tv_sec + tv_now.tv_usec / 1e6;

        double next_playout_time = t0 + playout_seq * 0.020;

        if (now >= next_playout_time){
            int buffer_idx = playout_seq % JITTER_BUFFER_SIZE;
            if (frame_status[buffer_idx]){
                sendto(out_fd, jitter_buffer[buffer_idx], 164, 0,
                       (struct sockaddr *)&player, sizeof(player));
                frame_status[buffer_idx] = 0;
            } 
            else {}
            playout_seq++;
            continue;
        }

        double sleep_s = next_playout_time - now - 0.001;
        if (sleep_s > 0){
            struct timespec sleep_ts;
            sleep_ts.tv_sec = (time_t)sleep_s;
            sleep_ts.tv_nsec = (long)((sleep_s - sleep_ts.tv_sec) * 1e9);
            nanosleep(&sleep_ts, NULL);
        }
    }
    return 0;
}
