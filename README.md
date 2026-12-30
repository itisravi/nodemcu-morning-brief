# NodeMCU Morning Briefing

I got a generic ESP8266 NodeMCU wifi dev board from Amazon.in and wanted to try
out a hello-world, but something more than a led-blinky and hence this project.

## What it is

A modular C++ firmware project for the ESP8266 (NodeMCU v1.0) that serves a
local morning briefing dashboard with an NTP clock, Open-Meteo weather,
Hacker News front-page stories, and a configurable watchlist of up to 10 stock
tickers persisted to LittleFS.

It uses a collapsible hamburger settings drawer to keep the landing page clean
and separates networking, data fetching, and HTML rendering into focused
headers (config.h, net_client.h, fetchers.h, web_ui.h).

After it powers on and connects to your local wifi, you can access it via http://briefing.local .

![Image 1](screen.png)

![Image 2](screen-hamburger.png)

Check the serial console for verbose output.

Developed using Google Gemini chat and VSCode + PlatformIO on Fedora 45.

## Project Structure

- `src/main.cpp` — Entry point, Wi-Fi startup via `WifiCreds`, and main loop.
- `src/config.h` — Shared configuration, runtime settings, and `wifi_config.h` include.
- `src/wifi_config.h` — Loads `/wifi.json` from LittleFS into `WifiCreds` without hardcoding secrets in `main.cpp`.
- `src/net_client.h` — Networking helpers and HTTPS/JSON fetching.
- `src/fetchers.h` — Weather, Hacker News, and stock quote fetchers.
- `src/web_ui.h` — Web server routes, dashboard HTML, and collapsible settings drawer.
- `data/wifi.json` — Local Wi-Fi credentials uploaded to LittleFS (ignored by Git).

## Wi-Fi Configuration (LittleFS)

Credentials are kept out of source files and read from LittleFS on boot:

1. Create `data/wifi.json` from `data/wifi.example.json`:
   ```json
   {
     "ssid": "YOUR_WIFI_SSID",
     "password": "YOUR_WIFI_PASSWORD"
   }
   ```

2.In VS Code, close the Serial Monitor so the serial port is free.

3.Open PlatformIO -> Project Tasks -> env:nodemcuv2 -> Platform:

    Click Build Filesystem Image

    Click Upload Filesystem Image

4.Flash firmware with Upload whenever C++ files change, then reopen the Serial Monitor at 115200 baud.

Note: Normal firmware uploads do not update data/wifi.json. Re-run Upload Filesystem Image whenever you edit it.
