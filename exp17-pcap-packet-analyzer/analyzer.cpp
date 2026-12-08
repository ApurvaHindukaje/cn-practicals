#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <iomanip>
#include <cstdint>
using namespace std;

uint16_t readU16BE(const uint8_t* p) {
    return (uint16_t)((p[0] << 8) | p[1]);
}

uint32_t readU32BE(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8)  |  (uint32_t)p[3];
}

uint16_t readU16Endian(const uint8_t* p, bool bigEndian) {
    if (bigEndian) return readU16BE(p);
    return (uint16_t)(p[0] | (p[1] << 8));
}

uint32_t readU32Endian(const uint8_t* p, bool bigEndian) {
    if (bigEndian) return readU32BE(p);
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

void printMac(const uint8_t* mac) {
    ios oldState(nullptr);
    oldState.copyfmt(cout);
    for (int i = 0; i < 6; i++) {
        cout << hex << setw(2) << setfill('0') << (int)mac[i];
        if (i < 5) cout << ":";
    }
    cout.copyfmt(oldState);
}

void printIp(const uint8_t* ip) {
    cout << (int)ip[0] << "." << (int)ip[1] << "."
         << (int)ip[2] << "." << (int)ip[3];
}

int main(int argc, char* argv[]) {
    string filename;
    if (argc >= 2) {
        filename = argv[1];
    } else {
        cout << "Enter Wireshark .pcap file path (e.g., sample_wired.pcap): ";
        getline(cin, filename);
        if (filename.empty()) getline(cin, filename);
    }

    ifstream file(filename.c_str(), ios::binary);
    if (!file) {
        cout << "Error: Cannot open file '" << filename << "'" << endl;
        return 1;
    }

    uint8_t globalHdr[24];
    if (!file.read((char*)globalHdr, 24)) {
        cout << "Error: File too small to be a valid .pcap file." << endl;
        return 1;
    }

    uint32_t magicLE = readU32Endian(globalHdr, false);
    bool bigEndian = false;
    if (magicLE == 0xa1b2c3d4 || magicLE == 0xa1b23c4d) {
        bigEndian = false;
    } else if (magicLE == 0xd4c3b2a1 || magicLE == 0x4d3cb2a1) {
        bigEndian = true;
    } else {
        cout << "Error: Invalid .pcap magic number! (Export from Wireshark as 'Wireshark/tcpdump - libpcap (*.pcap)')" << endl;
        return 1;
    }

    uint16_t verMajor = readU16Endian(globalHdr + 4, bigEndian);
    uint16_t verMinor = readU16Endian(globalHdr + 6, bigEndian);
    uint32_t snapLen  = readU32Endian(globalHdr + 16, bigEndian);
    uint32_t linkType = readU32Endian(globalHdr + 20, bigEndian);

    cout << "===============================================" << endl;
    cout << "PCAP Version : " << verMajor << "." << verMinor << endl;
    cout << "SnapLen      : " << snapLen << " bytes" << endl;
    cout << "Link Layer   : " << linkType << (linkType == 1 ? " (Ethernet)" : " (Other)") << endl;
    cout << "===============================================" << endl;

    if (linkType != 1) {
        cout << "Warning: Non-Ethernet link layer detected. Parser assumes Ethernet II." << endl;
    }

    int totalPackets = 0, ipv4Count = 0, arpCount = 0, tcpCount = 0, udpCount = 0;

    uint8_t pktHdr[16];
    while (file.read((char*)pktHdr, 16)) {
        uint32_t tsSec   = readU32Endian(pktHdr, bigEndian);
        uint32_t tsUsec  = readU32Endian(pktHdr + 4, bigEndian);
        uint32_t inclLen = readU32Endian(pktHdr + 8, bigEndian);
        uint32_t origLen = readU32Endian(pktHdr + 12, bigEndian);

        vector<uint8_t> data(inclLen);
        if (!file.read((char*)data.data(), inclLen)) break;

        totalPackets++;
        cout << "\n---------------- Packet #" << totalPackets << " ----------------" << endl;
        cout << "Timestamp: " << tsSec << "." << setw(6) << setfill('0') << tsUsec << setfill(' ')
             << " | Captured: " << inclLen << " B | Original: " << origLen << " B" << endl;

        if (inclLen < 14) {
            cout << "[Truncated Ethernet Header]" << endl;
            continue;
        }

        // 1. Ethernet II Header (14 bytes)
        uint16_t etherType = readU16BE(&data[12]);
        cout << "[1. ETHERNET II HEADER]" << endl;
        cout << "  Destination MAC : "; printMac(&data[0]); cout << endl;
        cout << "  Source MAC      : "; printMac(&data[6]); cout << endl;
        cout << "  EtherType       : 0x" << hex << setw(4) << setfill('0') << etherType << dec << setfill(' ');
        if (etherType == 0x0800) cout << " (IPv4)" << endl;
        else if (etherType == 0x0806) { cout << " (ARP)" << endl; arpCount++; continue; }
        else if (etherType == 0x86DD) { cout << " (IPv6)" << endl; continue; }
        else { cout << " (Other)" << endl; continue; }

        // 2. IPv4 Header (starts at offset 14)
        if (inclLen < 14 + 20) {
            cout << "[Truncated IPv4 Header]" << endl;
            continue;
        }
        ipv4Count++;
        const uint8_t* ip = &data[14];
        uint8_t version   = (ip[0] >> 4) & 0x0F;
        uint8_t ihlBytes  = (ip[0] & 0x0F) * 4;
        uint8_t tos       = ip[1];
        uint16_t totLen   = readU16BE(ip + 2);
        uint16_t id       = readU16BE(ip + 4);
        uint16_t flagsOff = readU16BE(ip + 6);
        uint8_t flags     = (flagsOff >> 13) & 0x07;
        uint16_t fragOff  = flagsOff & 0x1FFF;
        uint8_t ttl       = ip[8];
        uint8_t protocol  = ip[9];
        uint16_t ipCsum   = readU16BE(ip + 10);

        cout << "[2. IPv4 HEADER]" << endl;
        cout << "  Version         : " << (int)version << " | Header Length: " << (int)ihlBytes << " bytes" << endl;
        cout << "  TOS / DSCP      : 0x" << hex << (int)tos << dec << " | Total Length: " << totLen << " bytes" << endl;
        cout << "  Identification  : 0x" << hex << id << dec << " (" << id << ")" << endl;
        cout << "  Flags           : 0x" << hex << (int)flags << dec << " | Fragment Offset: " << fragOff << endl;
        cout << "  TTL             : " << (int)ttl << " | Protocol: " << (int)protocol;
        if (protocol == 6) cout << " (TCP)";
        else if (protocol == 17) cout << " (UDP)";
        else if (protocol == 1) cout << " (ICMP)";
        cout << endl;
        cout << "  Header Checksum : 0x" << hex << setw(4) << setfill('0') << ipCsum << dec << setfill(' ') << endl;
        cout << "  Source IP       : "; printIp(ip + 12); cout << endl;
        cout << "  Destination IP  : "; printIp(ip + 16); cout << endl;

        uint32_t l4Offset = 14 + ihlBytes;
        if (ihlBytes < 20) {
            cout << "[Invalid IPv4 Header Length]" << endl;
            continue;
        }

        // 3. TCP Header
        if (protocol == 6) {
            if (inclLen < l4Offset + 20) {
                cout << "[Truncated TCP Header]" << endl;
                continue;
            }
            tcpCount++;
            const uint8_t* tcp = &data[l4Offset];
            uint16_t srcPort = readU16BE(tcp + 0);
            uint16_t dstPort = readU16BE(tcp + 2);
            uint32_t seqNum  = readU32BE(tcp + 4);
            uint32_t ackNum  = readU32BE(tcp + 8);
            uint8_t tcpHdrLen = ((tcp[12] >> 4) & 0x0F) * 4;
            uint8_t tcpFlags = tcp[13];
            uint16_t winSize = readU16BE(tcp + 14);
            uint16_t tcpCsum = readU16BE(tcp + 16);
            uint16_t urgPtr  = readU16BE(tcp + 18);

            cout << "[3. TCP HEADER]" << endl;
            cout << "  Source Port     : " << srcPort << " | Dest Port: " << dstPort << endl;
            cout << "  Sequence Num    : " << seqNum << endl;
            cout << "  Ack Num         : " << ackNum << endl;
            cout << "  Header Length   : " << (int)tcpHdrLen << " bytes" << endl;
            cout << "  Flags           :";
            if (tcpFlags & 0x20) cout << " URG";
            if (tcpFlags & 0x10) cout << " ACK";
            if (tcpFlags & 0x08) cout << " PSH";
            if (tcpFlags & 0x04) cout << " RST";
            if (tcpFlags & 0x02) cout << " SYN";
            if (tcpFlags & 0x01) cout << " FIN";
            cout << " (0x" << hex << (int)tcpFlags << dec << ")" << endl;
            cout << "  Window Size     : " << winSize << endl;
            cout << "  Checksum        : 0x" << hex << setw(4) << setfill('0') << tcpCsum << dec << setfill(' ')
                 << " | Urgent Ptr: " << urgPtr << endl;
        }
        // 4. UDP Header
        else if (protocol == 17) {
            if (inclLen < l4Offset + 8) {
                cout << "[Truncated UDP Header]" << endl;
                continue;
            }
            udpCount++;
            const uint8_t* udp = &data[l4Offset];
            uint16_t srcPort = readU16BE(udp + 0);
            uint16_t dstPort = readU16BE(udp + 2);
            uint16_t udpLen  = readU16BE(udp + 4);
            uint16_t udpCsum = readU16BE(udp + 6);

            cout << "[4. UDP HEADER]" << endl;
            cout << "  Source Port     : " << srcPort << " | Dest Port: " << dstPort << endl;
            cout << "  Length          : " << udpLen << " bytes" << endl;
            cout << "  Checksum        : 0x" << hex << setw(4) << setfill('0') << udpCsum << dec << setfill(' ') << endl;
        }
    }

    cout << "\n=================== SUMMARY ===================" << endl;
    cout << "Total Packets : " << totalPackets << endl;
    cout << "IPv4 Packets  : " << ipv4Count << endl;
    cout << "ARP Packets   : " << arpCount << endl;
    cout << "TCP Packets   : " << tcpCount << endl;
    cout << "UDP Packets   : " << udpCount << endl;
    cout << "===============================================" << endl;

    return 0;
}
