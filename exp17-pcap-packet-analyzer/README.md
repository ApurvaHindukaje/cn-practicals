# Experiment 17: Wireshark Wired Packet Format Analyzer (C++ for Windows)

## How to Export a Capture from Wireshark for This Program
1. Capture wired traffic on the **Ethernet** interface in Wireshark.
2. Go to **File -> Save As...**
3. Set **Save as type** to **`Wireshark/tcpdump/... - libpcap (*.pcap)`** (NOT `.pcapng`).
4. Save it as `capture.pcap` in this folder.

## How to Compile & Run (Windows)
```bat
g++ analyzer.cpp -o analyzer.exe
analyzer.exe capture.pcap
```
Or test immediately with the included sample capture:
```bat
analyzer.exe sample_wired.pcap
```
