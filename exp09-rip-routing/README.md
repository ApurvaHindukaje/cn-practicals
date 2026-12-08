# Experiment 9: Dynamic Routing Deployment via RIPv2 (Cisco Packet Tracer)

## Topology
* **PC0** (`192.168.1.2/24`, Gateway `192.168.1.1`) <--> **Router0 (R1)** (`Gig0/0`: `192.168.1.1/24`, `Gig0/1`: `10.0.0.1/30`)
* **R1** <--> **Router1 (R2)** (`Gig0/1`: `10.0.0.2/30`, `Gig0/0`: `192.168.2.1/24`) <--> **PC1** (`192.168.2.2/24`, Gateway `192.168.2.1`)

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

router rip
 version 2
 no auto-summary
 passive-interface gig0/0
 network 192.168.1.0
 network 10.0.0.0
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

router rip
 version 2
 no auto-summary
 passive-interface gig0/0
 network 192.168.2.0
 network 10.0.0.0
exit

end
write memory
```

---

## Verification Commands
```ios
show ip route rip
show ip protocols
debug ip rip
```
* Turn off debug after viewing: `undebug all`.
* On **PC0** Command Prompt: `ping 192.168.2.2` and `tracert 192.168.2.2`.
