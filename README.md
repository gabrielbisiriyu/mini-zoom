
# Mini-Zoom Terminal Chat App with Voice and File Sharing

A lightweight C-based terminal chat application with support for:
-  Real-time text messaging
-  Peer-to-peer voice calls over UDP
-  File sharing with automatic download

---

##  Requirements

Make sure the following dependencies are installed on your system:

```bash
sudo apt update
sudo apt install build-essential alsa-utils
```

- `build-essential`: for `gcc`, `make`, and development tools.
- `alsa-utils`: for audio support (`arecord` and `aplay`).

You only need to run this **once**, and **you can run it from any directory**.

---

##  How to Run the App (Single Computer)

### 1. Set up your project folder

Make sure your project contains:
- `Makefile`
- `src/server.c`
- `src/client.c`
- `src/voice_udp.c`
- `include/common.h`

### 2. Build everything

```bash
make
```

### 3. Start the server (in one terminal)

```bash
./build/server
```

### 4. Start clients (in separate terminals)

```bash
./build/client 127.0.0.1 41792
```

> Use different terminals and usernames for each client.

---


##  Run on Multiple Computers (Same Network)

### 1. Get your server’s IP

Run this on the server computer:

```bash
ip a | grep inet
```

Look for your LAN IP, e.g. ` inet 172.18.80.114/20 brd 172.18.95.255 scope global eth0`
 and note down  '172.18.80.114'

### 2. Start the server

```bash
./build/server
```

### 3. Connect from other computers

From other computers on the same network:

```bash
./build/client 192.168.1.10 41792
```

Replace `192.168.1.10` with the actual server IP from the server computer that runs on port 41792

> Make sure all devices are connected to the same Wi-Fi or Ethernet network.

---

##   Features

- **Messaging**: Type and send messages instantly.
- **Voice Calls**: `/call <username>` to initiate a UDP-based audio call.
- **Accept/Reject**: `/accept <username>` or `/reject <username>`
- **Hangup**: `/hangup` to end voice calls.
- **File Transfer**: `/sendfile <filename>` to share files, which will be auto-downloaded into a `downloads/` folder.

---

##  Notes

- Port used: `41792` (can be changed in code)
- Make sure `voice_udp` has permission to run and use audio devices.
- The program uses TCP for chat and UDP for voice.

---



---

## 🛠 Troubleshooting

- **Audio not working?**
    - Ensure your system supports `arecord` and `aplay` (ALSA)
    - Try running `arecord test.wav` and `aplay test.wav` manually
- **File issues?**
    - Ensure file exists and has correct permissions
- **Can't connect?**
    - Verify correct IP and port
    - Ensure firewall isn’t blocking connections

---


