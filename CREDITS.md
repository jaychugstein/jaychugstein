# Credits

POOM BOX was made by Jay Chugstein for the POOM handheld. His code is under the MIT licence (see `LICENSE`). His face, glasses, dances, letters and lines were made for this app.

## What he's built on

POOM BOX is built inside the POOM firmware and uses these parts of it. None of their code is copied into his files.

| Part | By | Licence | What he uses it for |
| --- | --- | --- | --- |
| [POOM firmware](https://github.com/The-POOM/the_poom): board, button, I2C and WS2812 light drivers | THE POOM | MIT | buttons, screen, motion chip, lights |
| POOM modules `poom_imu_stream`, `poom_led_rainbow`, `poom_sbus`, `poom_arduboy_display` | THE POOM | part of the POOM firmware | waking the motion chip, sharing the lights and screen, button messages |
| [ESP-IDF](https://github.com/espressif/esp-idf) (with FreeRTOS and NVS) | Espressif Systems | Apache-2.0 (FreeRTOS: MIT) | the framework the firmware runs on, and saving his song count |
