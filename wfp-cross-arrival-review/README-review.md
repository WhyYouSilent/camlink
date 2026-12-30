# Cross-arrival WFP fixture (isolated CI only)
This is **not CamLink Setup**, a receiver, a production policy mint or a user-PC
test. It runs only in WhyYouSilent/camlink, refs/heads/camlink-wfp-lab on a fresh
GitHub-hosted Windows Server 2025 runner, not self-hosted. No live camera/phone,
VPN, third-party product endpoint, user-PC download/install or paid lab provisioning.
Missing WSL2 Ubuntu, Python in existing guest, Windows Docker NAT, disk headroom,
exact virtual host NICs, official matching Windows ServerCore digest, event collection,
exact BFE readback or actual two-peer baseline -> fail with UNCONFIRMED / no PASS.
No fallback to local loopback or mock, no distro install or security change.
After actual WSL2/Python/route, Docker NAT, local named pipe and 12GiB disk preflight,
one explicit reviewed workflow opt-in permits only Microsoft MCR ServerCore
LTSC2025 10.0.26100.34034 manifest list, pinned by SHA256:
ff9b3cd907a8ad1f2634cb194f9687eee3f78698a08c39abb66e9752876f3a95.
Both list and unique Windows/amd64 child manifest bytes are hashed and checked.
Compressed layers <=8GiB, available disk >=max(12GiB,2x compressed); pull only
immutable child digest with empty process-local Docker credential config, max
300s, exact image id/config digest, RepoDigests, OS/architecture/version verified.
Never pull a mutable tag; no credential/payment request; no alternate image.
The runner creates one exact digest-verified image process-isolated peer container (no port publish,
no host mount), and a temporary WSL source /32 alias chosen from selected Docker
NAT CIDR. The Linux alias uses an explicit /32 route to the selected host address
via its WSL gateway. Only the exact foreign disposable vNIC is weak-host receive/send
enabled and gains exact /32 return route; existing flags are saved and restored.
Selected Docker peer and foreign WSL alias both send to **same selected local IPv4
and TCP51080 / UDP51082, both source addresses inside same selected CIDR**.
Before WFP, both actual echoes must pass, UDP WSARecvMsg IP_PKTINFO must prove same
destination and expected distinct actual arrival indexes converted to LUIDs.
If Windows HNS anti-spoof, routing, firewall or WSL behavior blocks this topology,
baseline fails and there is no classification proof.
The native fixture then uses the copied reviewed exact WFP descriptor builders,
guard readback and lease filters, exact app identity, real owner SID, dynamic
lease, and independent guard drop events matching application, local/remote IP,
protocol, local/remote port, exact guard filter ID and bounded phase time.
Selected new TCP/UDP echo ALLOW; foreign same-CIDR cross-arrival new TCP/UDP DENY
with exact guard drops; after lease closure both new flows DENY; independent
guard/sublayer/lease absence after exact cleanup, both peer echoes RESTORED.
Final marker only after normal successful native exit and strict cleanup of
exact owned rules/aliases/routes/flags/container. Unknown remains failure, and
disposable VM destruction is last containment; no force-delete unknown object.
This does not prove established-flow reauthorization, IPv6, outgoing flows,
physical Windows11/FlClashX arbitration, AirPlay media, or USB. It is an inbound
IPv4 **new flow** classification fixture only. Production remains disabled until
separate live acceptance. Source may be staged in isolated branch; workflow will
start only on exact lab branch/path push or manual dispatch under same guard.

