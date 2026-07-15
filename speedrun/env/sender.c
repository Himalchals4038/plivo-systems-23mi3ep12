/* BASELINE SENDER (C) — naive on purpose. Rewrite it (C, C++, Go, or Rust).
 *
 * Ports (all 127.0.0.1):
 *   bind 47010  <- harness source delivers frame i here at t0 + i*20ms
 *                  (format: 4-byte big-endian seq + 160-byte payload)
 *   send 47001  -> relay uplink toward the receiver (YOUR wire format)
 *   bind 47004  <- feedback from your receiver, via the relay (optional)
 *
 * This baseline forwards each frame once, unchanged, and ignores feedback.
 * No redundancy, no retransmission. It cannot pass. That is the point.
 *
 * Env vars available if you want them: T0 (epoch seconds, float),
 * DURATION_S, DELAY_MS. The harness kills this process when the run ends,
 * so a forever-loop is fine.
 *
 * build: make        run: python3 run.py --delay_ms 60
 */
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define N_REDUNDANT 1
#define HISTORY_SIZE (N_REDUNDANT + 1)
unsigned char frame_history[HISTORY_SIZE][164];

int main(void){
    int in_fd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in in_addr ={0};

    in_addr.sin_family = AF_INET;
    in_addr.sin_port = htons(47010);
    in_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    
    if (bind(in_fd, (struct sockaddr *)&in_addr, sizeof in_addr) < 0){
        perror("bind 47010");
        return 1;
    }

    int out_fd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in relay ={0};
    relay.sin_family = AF_INET;
    relay.sin_port = htons(47001);
    relay.sin_addr.s_addr = inet_addr("127.0.0.1");

    unsigned char bundle[164 * HISTORY_SIZE];
    int head = 0;

    for (;;){
        ssize_t n = recvfrom(in_fd, frame_history[head], 164, 0, NULL, NULL);
        if (n <= 0) continue;

        for (int i = 0; i < HISTORY_SIZE; ++i){
            int frame_index = (head - i + HISTORY_SIZE) % HISTORY_SIZE;
            memcpy(bundle + i * 164, frame_history[frame_index], 164);
        }

        sendto(out_fd, bundle, sizeof(bundle), 0, (struct sockaddr *)&relay, sizeof relay);
        head = (head + 1) % HISTORY_SIZE;
    }
    return 0;
}
