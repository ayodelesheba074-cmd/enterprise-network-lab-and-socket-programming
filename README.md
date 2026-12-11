# Enterprise Network Configuration & C Socket Programming Lab

Hands-on network engineering and systems communication project completed for **COSC 3342: Computer Networks** at Houston Christian University[cite: 2]. This repository combines physical Cisco hardware configuration, dynamic OSPF routing across multi-group subnets, wireless LAN deployment, and custom C socket applications for TCP/UDP messaging and file transfer[cite: 2, 3, 5, 6, 7].

---

## Project Architecture & Components

### 1. Layer 2 Switching & ARP/MAC Verification (`configs/S1_config.txt`)
* **Hardware:** Cisco Catalyst 2960 Series Switch (`S1`)[cite: 2, 5]
* **Implementation:** Configured management SVI (`Vlan1` at `192.168.2.100/24`), console/VTY line security, and verified dynamic MAC address learning across access ports (`Fa0/1`, `Fa0/3`, `Fa0/7`)[cite: 2, 5].
* **Verification:** Validated IP-to-MAC resolution via host ARP tables and confirmed 0.0% ICMP packet loss across local hosts (`192.168.2.3`, `192.168.2.5`, `192.168.2.10`)[cite: 2].

### 2. Inter-Network Routing with OSPF (`configs/Router4_config.txt`)
* **Hardware:** Cisco 2911 Integrated Services Router (`Router4`)[cite: 2, 3]
* **Implementation:**
  * `GigabitEthernet0/0` (LAN): `10.10.4.1/24` connected to Group 4 internal switch/hosts[cite: 3].
  * `GigabitEthernet0/1` (WAN): `10.100.4.101/16` connected to the HCU backbone switch[cite: 3].
  * Configured **OSPF Process 1 (Area 0)** advertising `10.10.4.0/24` and `10.100.0.0/24`[cite: 2, 3].
* **Verification:** Established `FULL` neighbor adjacencies (`10.2.2.2`, `10.10.7.1`) and verified end-to-end ICMP reachability to external group subnets (`10.10.2.1`, `10.10.3.1`, `10.10.3.21`, `10.10.6.1`, `10.10.7.1`)[cite: 2].

### 3. Wireless Router & WLAN Deployment
* **Hardware:** WAVLINK Dual-Band Wireless Router (`RNGesus - 5G`)[cite: 2]
* **Implementation:** Deployed DHCP-backed wireless subnet (`192.168.20.0/24`, Gateway `192.168.20.1`) bridged to the lab gateway (`192.168.2.1`), verifying multi-client connectivity and latency across macOS and Windows hosts[cite: 2].

### 4. Socket Programming in C (`socket-programming/`)
Built low-level POSIX socket applications in C (`gcc` on Ubuntu Linux) to handle structured network payloads[cite: 2, 6, 7]:
* **`tcp_server.c` & `tcp_client.c`:** Custom application-layer framing protocol supporting both text messages (`MSG\n` + 32-bit network-byte-order length prefix) and binary/text file transfers (`FILE <filename>\n` + payload stream saved with a `received_` prefix)[cite: 6, 7].
* **UDP Datagram Testing:** Implemented connectionless UDP client/server datagram exchange over port `5000`[cite: 2].

---

## How to Build & Run the TCP Socket Programs

### Compile
```bash
cd socket-programming
gcc tcp_server.c -o tcp_server
gcc tcp_client.c -o tcp_client
```

### Run the Server
```bash
./tcp_server 5000
```

### Send a Message or File from the Client
```bash
# Send a text message
./tcp_client 127.0.0.1 5000 msg "Hello from Group RNGesus"

# Transfer a file
./tcp_client 127.0.0.1 5000 file sample.txt
```

---

## Security Hygiene Note
Type 5 (`MD5`) and Type 7 Cisco IOS password hashes in `configs/` have been sanitized prior to public version control upload[cite: 3, 5].
