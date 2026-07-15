# Protocol Design Notes

The design employs a low-latency, proactive error correction strategy. Sender uses Forward Error Correction (FEC), bundling the current frame with one previous frame (`N_REDUNDANT=1`) into a single UDP packet, ensuring each frame is sent twice and capping bandwidth overhead at 2.0x. Receiver utilizes a clock-driven jitter buffer to absorb network delay, reordering, and duplicates. It places incoming frames into a circular buffer and plays them out at a steady 20ms interval synchronized to the start time `T0`. This decouples playout from the chaotic arrival of network packets.

For grading, a `delay_ms` of *80* is recommended.

This value provides a robust buffer against the jitter and reordering seen in typical profiles. The design's primary weakness is burst packet loss; if the network drops two consecutive packets, a frame and its redundant copy will both be lost, resulting in a deadline miss.
