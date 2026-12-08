# Experiment 15: Subnetting & IP Addressing Scheme in Cisco Packet Tracer

## Given Network: `192.168.1.0/24` -> Divide into 4 Equal Subnets (FLSM)
* Borrow **2 host bits** ($2^2 = 4$ subnets).
* New Prefix: `/26` -> Subnet Mask: `255.255.255.192`.
* Block size: $256 - 192 = 64$ addresses per subnet ($62$ usable hosts per subnet).

### Subnetting Table
| Subnet | Network ID | Subnet Mask | First Usable Host (Gateway) | Last Usable Host | Broadcast Address |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Subnet 1 (Dept A) | `192.168.1.0/26` | `255.255.255.192` | `192.168.1.1` | `192.168.1.62` | `192.168.1.63` |
| Subnet 2 (Dept B) | `192.168.1.64/26` | `255.255.255.192` | `192.168.1.65` | `192.168.1.126` | `192.168.1.127` |
| Subnet 3 (Dept C) | `192.168.1.128/26` | `255.255.255.192` | `192.168.1.129` | `192.168.1.190` | `192.168.1.191` |
| Subnet 4 (WAN / Spare) | `192.168.1.192/26` | `255.255.255.192` | `192.168.1.193` | `192.168.1.254` | `192.168.1.255` |

---

## Cisco Packet Tracer Setup (1 Router + 2 Switches + 4 PCs)
* **Router0 `Gig0/0`** -> **Switch0** -> **PC0** (`192.168.1.2`), **PC1** (`192.168.1.3`)
* **Router0 `Gig0/1`** -> **Switch1** -> **PC2** (`192.168.1.66`), **PC3** (`192.168.1.67`)

### Router0 Copy-Paste IOS CLI Configuration
```ios
enable
configure terminal
hostname R1

interface gig0/0
 ip address 192.168.1.1 255.255.255.192
 no shutdown
exit

interface gig0/1
 ip address 192.168.1.65 255.255.255.192
 no shutdown
exit

end
write memory
show ip interface brief
show ip route
```

### PC IP Configurations
* **PC0:** IP `192.168.1.2`, Mask `255.255.255.192`, Gateway `192.168.1.1`
* **PC1:** IP `192.168.1.3`, Mask `255.255.255.192`, Gateway `192.168.1.1`
* **PC2:** IP `192.168.1.66`, Mask `255.255.255.192`, Gateway `192.168.1.65`
* **PC3:** IP `192.168.1.67`, Mask `255.255.255.192`, Gateway `192.168.1.65`

### Testing Commands
* Same subnet: From PC0 -> `ping 192.168.1.3` (Direct L2 switch).
* Cross subnet: From PC0 -> `ping 192.168.1.66` (Routed via `R1`).
* Wrong subnet mask test (for viva): Change PC1 mask to `255.255.255.0` and observe ARP/gateway mismatch.
