# My ceiling — person detection on the ESP32-S3

<!--
Session 6. Fill this in as you go, then commit it as "FINAL: my ceiling".
- 96 × 96: GUESS the time before you flash, then write the measured time.
- 160 × 160 and 48 × 48: PREDICT from your measured 96 px time
  (× 2.8 and ÷ 4 — slide "More pixels, more stops"), then measure.
- Accuracy: the validation accuracy on Edge Impulse's "Transfer learning" page
  after training (for 96 px it is already there in the cloned project).
- The three questions at the bottom are the homework: answer each with
  "time" or "memory" and one reason — from your measurements or the slides.
-->

| Image size | My prediction | Measured | FPS | Accuracy |
|------------|---------------|----------|-----|----------|
| 96 × 96 | guess: 4000 ms | 4375 ms | 0.23 | 80.7% |
| 160 × 160 | 4375 × 2.8 = 12250 ms | 12114 ms | 0.083 | 83.2% |
| 48 × 48 | 4375 ÷ 4 = 1094 ms | 1025 ms | 0.98 | 66.1% |

## Which budget breaks first — time or memory?

1. A doorbell: decide "person or not" within 1 second of the button press, at 96 × 96.
   → Time. My model takes 4375 ms, which is much longer than the required 1 second.

2. A people counter: keeps one 320 × 240 colour photo in memory and checks it once a minute.
   → Memory. The RGB image needs 230400 bytes, which takes up a large part of the ESP32's internal RAM. Processing once per minute makes speed less critical.

3. Your team's project: which budget is tighter for your model, and why?
   → Time. Our project, Whispryn, uses a Raspberry Pi 5 and a ReSpeaker microphone array. Since we process audio, the system needs to handle incoming sound and produce results without too much delay. The Raspberry Pi 5 has more available memory than an ESP32-S3, so I expect processing time to be the tighter budget. We still need to verify this through measurements.
