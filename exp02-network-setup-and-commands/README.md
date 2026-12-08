# Experiment 2: Small Network Setup, Windows Networking Commands & Cisco Packet Tracer Switch/Router Config

---

## Part (a): Wired/Wireless Setup & Windows Networking Commands

### 1. Basic LAN Setup (2 to 4 Windows PCs)
1. **Wired:** Connect PCs to a Switch/Hub using Straight-Through Cat5e/Cat6 Ethernet cables (RJ-45). For direct PC-to-PC (peer-to-peer) without a switch, use a Crossover cable (or Auto-MDI-X on modern NICs).
2. **Wireless:** Connect PCs to the same Wi-Fi Access Point / Router SSID.
3. **Assign Static IPs (Windows):**
   * Open `ncpa.cpl` -> Right-click Ethernet/Wi-Fi -> **Properties** -> **IPv4** -> **Use the following IP address**:
     * PC 1: `192.168.1.10`, Mask: `255.255.255.0`, Gateway: `192.168.1.1`
     * PC 2: `192.168.1.11`, Mask: `255.255.255.0`, Gateway: `192.168.1.1`
     * PC 3: `192.168.1.12`, Mask: `255.255.255.0`, Gateway: `192.168.1.1`
   * Or via Admin CMD (`netsh`):
     ```bat
     netsh interface ip set address name="Ethernet" static 192.168.1.10 255.255.255.0 192.168.1.1
     ```
4. **Disable Windows Firewall temporarily if `ping` or sockets are blocked** (or allow port 8080).

### 2. Hands-On Windows Commands (Copy-Paste in CMD)
```bat
ipconfig /all
ping 192.168.1.11
ping -n 4 127.0.0.1
pathping 192.168.1.1
arp -a
netstat -ano
nbtstat -n
nbtstat -a 192.168.1.11
nslookup google.com
route print
tracert 8.8.8.8
nmap -sn 192.168.1.0/24
nmap -sT 192.168.1.11
```

*Note:* `nmap` requires Nmap for Windows to be installed (`nmap.org`). All other commands are built into Windows.

---

## Part (b): Switch & Router Configuration in Cisco Packet Tracer (Copy-Paste IOS CLI)

### Topology
* `PC0` (`192.168.10.2/24`, GW `192.168.10.1`) -> `Switch0` (`Fa0/1`, VLAN 10)
* `PC1` (`192.168.20.2/24`, GW `192.168.20.1`) -> `Switch0` (`Fa0/2`, VLAN 20)
* `Switch0` (`Fa0/24`, Trunk) -> `Router0` (`Gig0/0` with subinterfaces, OR connect `Switch0` ports to two separate Router interfaces `Gig0/0` and `Gig0/1`).

### Switch0 Configuration (VLANs & Switch Port Assignment)
```ios
enable
configure terminal
hostname S1

vlan 10
 name SALES
vlan 20
 name IT
exit

interface range fa0/1 - 5
 switchport mode access
 switchport access vlan 10
 no shutdown
exit

interface range fa0/6 - 10
 switchport mode access
 switchport access vlan 20
 no shutdown
exit

interface fa0/24
 switchport mode trunk
 no shutdown
exit

end
write memory
show vlan brief
```

### Router0 Configuration (Router-on-a-Stick)
```ios
enable
configure terminal
hostname R1

interface gig0/0
 no shutdown
exit

interface gig0/0.10
 encapsulation dot1Q 10
 ip address 192.168.10.1 255.255.255.0
exit

interface gig0/0.20
 encapsulation dot1Q 20
 ip address 192.168.20.1 255.255.255.0
exit

end
write memory
show ip interface brief
show ip route
```
