# Offline voice shortcuts

Voice input is optional. The controller starts with no templates and the microphone off. A connected host must support the OpenBikeControl camera and lap actions. Voice runs on the StickS3. No cloud service, account, phone or speech model is required.

## Train two words

1. Open the **VOICE** page by holding the face button to cycle through the pages. Release both buttons before training.
2. At **Train CAMERA**, hold the face button and wait for **Speak now**. Say “camera”, allow a brief pause and release. Keep holding during the initial **Wait...** prompt while the ES8311 warms up.
3. At **Train LAP**, repeat with “lap”. If prompted to repeat, use distinct pronunciations.
4. At **Hold to talk**, hold the face button, wait for **Speak now**, say one of the two words, then release. A confident match sends one action. A rejected or cancelled attempt sends nothing.

Tap the side button to erase both templates. Hold it for 650 ms to return to the ride page. Pressing both buttons cancels a recording. Templates also disappear on reboot. Disconnecting or leaving the page stops active recording.

## Limits

This is speaker-dependent acoustic matching. The device learns what the rider says during enrollment and cannot verify that the spoken words actually mean “camera” and “lap”. Use a consistent distance from the microphone and train in the same room as the bike. Fans, speech and vibration can cause false matches. The only possible voice actions are camera change (0x40) and lap marker (0x35). A lap marker can affect recorded splits.

Capture is limited to 80 frames of 20 ms, with a separate timeout. Speak briefly and release soon after the word. The microphone supplies a temporary 80 ms PCM block. The firmware clears this block when capture stops. It stores only numeric features in RAM for matching and sends only the resulting button action over BLE. No audio files, persistent templates or audio streams are created.

## Verification

Run the portable tests from the repository root with a C++11 compiler.

```sh
c++ -std=c++11 -Wall -Wextra -Werror -Iinclude tests/voice.cpp -o /tmp/bg-voice
/tmp/bg-voice
```

These tests use numeric features. They cover silence, short transients, constant noise, duplicate enrollment, timing and volume variation, unknown words, ambiguous matches and the two action codes. They do not establish recognition accuracy for a real speaker. Before relying on the controls, test both commands repeatedly on the actual device in a disposable ride, including fan noise, a disconnected host and accidental presses. Tune the rejection thresholds only with measured results.
