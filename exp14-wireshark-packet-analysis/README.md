# Experiment 14: Packet Format Analysis (Ethernet, IP, TCP, UDP) using Wireshark (Wired & Wireless)

## How to Capture in Peer-to-Peer Mode (Windows)
1. Open **Wireshark** -> Select **Ethernet** (wired) or **Wi-Fi** (wireless).
2. Run any peer-to-peer program (e.g., `exp18` TCP Chat, `exp19` UDP Chat, `exp12` TCP Transfer, `exp13` UDP Transfer) on port `8080`.
3. Apply Wireshark Display Filter:
   * `tcp.port == 8080` (for TCP)
   * `udp.port == 8080` (for UDP)
   * `ip.addr == <peer_ip>`

---

## 1. Ethernet II Frame Format (14 Bytes Header + Payload + 4 Bytes FCS)
| Field | Size | Description |
| :--- | :--- | :--- |
| Destination MAC | 6 bytes | Hardware MAC address of receiver (or next hop) |
| Source MAC | 6 bytes | Hardware MAC address of sender |
| EtherType / Type | 2 bytes | Upper-layer protocol (`0x0800` = IPv4, `0x0806` = ARP, `0x86DD` = IPv6) |
| Payload | 46–1500 bytes | Encapsulated IP packet |
| FCS (CRC-32) | 4 bytes | Frame Check Sequence (usually stripped by NIC before Wireshark sees it) |

* **Wired vs. Wireless Difference in Wireshark:** Wired captures show **Ethernet II (IEEE 802.3)** headers directly. Standard Windows Wi-Fi captures often show fake Ethernet II headers unless Monitor Mode is enabled, in which case **IEEE 802.11** headers appear (with Frame Control, Duration, up to 4 MAC addresses: BSSID, SA, DA, RA/TA).

---

## 2. IPv4 Header Format (20 Bytes Minimum)
| Field | Size | Description |
| :--- | :--- | :--- |
| Version | 4 bits | `4` for IPv4 |
| IHL (Header Length) | 4 bits | Number of 32-bit words (typically `5` = 20 bytes) |
| DSCP / ECN (TOS) | 8 bits | Quality of Service / congestion flags |
| Total Length | 16 bits | Total IP packet size (Header + Data, max 65,535 bytes) |
| Identification | 16 bits | Unique ID for packet fragmentation/reassembly |
| Flags | 3 bits | Bit 0: Reserved, Bit 1: DF (Don't Fragment), Bit 2: MF (More Fragments) |
| Fragment Offset | 13 bits | Position of fragment in original datagram |
| Time to Live (TTL) | 8 bits | Max hops before packet is dropped (Windows default: `128`, Linux: `64`) |
| Protocol | 8 bits | `1` = ICMP, `6` = TCP, `17` = UDP |
| Header Checksum | 16 bits | Error-checking sum of the IPv4 header |
| Source IP | 32 bits | Sender's IPv4 address |
| Destination IP | 32 bits | Receiver's IPv4 address |

---

## 3. TCP Header Format (20 Bytes Minimum)
| Field | Size | Description |
| :--- | :--- | :--- |
| Source Port | 16 bits | Sender's ephemeral/service port |
| Destination Port | 16 bits | Receiver's port (e.g., `8080`) |
| Sequence Number | 32 bits | Byte sequence number of first payload byte (or ISN during SYN) |
| Acknowledgment Number | 32 bits | Next expected sequence number (`ACK` flag set) |
| Data Offset | 4 bits | TCP header length in 32-bit words (`5` = 20 bytes) |
| Reserved + Flags | 12 bits | Control bits: `URG`, `ACK`, `PSH`, `RST`, `SYN`, `FIN` |
| Window Size | 16 bits | Flow-control receive buffer size |
| Checksum | 16 bits | Covers TCP pseudo-header + header + data |
| Urgent Pointer | 16 bits | Offset for urgent data (used when `URG=1`) |

* **3-Way Handshake observed in Wireshark:** `SYN` -> `SYN, ACK` -> `ACK`.

---

## 4. UDP Header Format (8 Bytes Fixed)
| Field | Size | Description |
| :--- | :--- | :--- |
| Source Port | 16 bits | Sender port (optional, `0` if unused) |
| Destination Port | 16 bits | Receiver port (e.g., `8080`) |
| Length | 16 bits | Total length of UDP header (8 bytes) + payload |
| Checksum | 16 bits | Error detection over pseudo-header, UDP header, and data |
