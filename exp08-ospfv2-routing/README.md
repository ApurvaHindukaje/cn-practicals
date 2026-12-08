# Experiment 8: Dynamic Routing Deployment via Single-Area OSPFv2 (Cisco Packet Tracer)

## Topology
* **PC0** (`192.168.1.2/24`, Gateway `192.168.1.1`) <--> **Router0 (R1)** (`Gig0/0`: `192.168.1.1/24`, `Se0/0/0` or `Gig0/1`: `10.0.0.1/30`)
* **R1** <--> **Router1 (R2)** (`Se0/0/0` or `Gig0/1`: `10.0.0.2/30`, `Gig0/0`: `192.168.2.1/24`) <--> **PC1** (`192.168.2.2/24`, Gateway `192.168.2.1`)
*(If using Serial DCE/DTE cable between R1 and R2, add `clock rate 64000` on the DCE side, e.g., R1 `Se0/0/0`. If using GigabitEthernet `Gig0/1`, skip `clock rate`.)*

---

## Router 1 (R1) Copy-Paste CLI Configuration
```ios
enable
configure terminal
hostname R1

interface gig0/0
 ip address 192.168.1.1 255.255.255.0
 no shutdown
exit

interface gig0/1
 ip address 10.0.0.1 255.255.255.252
 no shutdown
exit

router ospf 1
 router-id 1.1.1.1
 passive-interface gig0/0
 network 192.168.1.0 0.0.0.255 area 0
 network 10.0.0.0 0.0.0.3 area 0
exit

end
write memory
```

---

## Router 2 (R2) Copy-Paste CLI Configuration
```ios
enable
configure terminal
hostname R2

interface gig0/0
 ip address 192.168.2.1 255.255.255.0
 no shutdown
exit

interface gig0/1
 ip address 10.0.0.2 255.255.255.252
 no shutdown
exit

router ospf 1
 router-id 2.2.2.2
 passive-interface gig0/0
 network 192.168.2.0 0.0.0.255 area 0
 network 10.0.0.0 0.0.0.3 area 0
exit

end
write memory
```

---

## Verification Commands
```ios
show ip ospf neighbor
show ip route ospf
show ip protocols
show ip ospf interface brief
```
* On **PC0** Command Prompt: `ping 192.168.2.2` and `tracert 192.168.2.2`.
