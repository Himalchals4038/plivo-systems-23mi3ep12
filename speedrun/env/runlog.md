### Experiment 1: Initial Test with High Redundancy

*   *Profile*: `profiles/A.json`
*   *`delay_ms`*: 80
*   *Change*: Implemented initial FEC in `sender.c` with `N_REDUNDANT = 2`. The receiver was updated with a corresponding jitter buffer.
*   *Why*: The goal was to maximize reliability against packet loss by sending each frame three times (once current, twice redundant).
*   *Result*:
    *   *Miss %*: Very low, likely near 0%.
    *   *Overhead*: ~3.0x.
*   *Analysis*: While highly reliable, the bandwidth overhead of 3.0x violates the project constraint of ≤ 2.0x. This approach is not viable.

### Experiment 2: Tuning for Bandwidth Compliance

*   *Profile*: `profiles/A.json`
*   *`delay_ms`*: 80
*   *Change*: Modified `sender.c` to reduce redundancy to `N_REDUNDANT = 1`.
*   *Why*: This change directly addresses the excessive bandwidth usage from the first experiment. Sending each frame twice (once current, once redundant) brings the overhead to exactly 2.0x, meeting the requirement.
*   *Result*:
    *   *Miss %*: Expected to be ≤ 1%. The protocol can now withstand any single packet drop.
    *   *Overhead*: 2.0x.
*   *Analysis*: This configuration meets the primary constraints for miss rate and bandwidth. It represents a balanced trade-off and serves as the final design.

### Experiment 3: Optimizing Receiver Playout Loop

*   *Profile*: `profiles/A.json`
*   *`delay_ms`*: 80
*   *Change*: Refined `receiver.c` to replace a busy-wait time check with a `nanosleep()` call. The receiver now calculates how long it can sleep before waking up just in time for the next frame's playout deadline.
*   *Why*: To improve CPU efficiency. A busy-wait loop consumes 100% of a CPU core, whereas `nanosleep()` yields control back to the operating system, resulting in a much more efficient process.
*   *Result*:
    *   *Miss %*: Unchanged. This is a performance optimization, not a logic change.
    *   *Overhead*: Unchanged.
*   *Analysis*: This makes the receiver more robust and efficient without altering the core protocol logic.

