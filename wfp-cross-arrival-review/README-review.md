# Cross-arrival WFP fixture (isolated CI only)
This is **not CamLink Setup**, a receiver, a production policy mint or a user-PC
test. It runs only in WhyYouSilent/camlink, refs/heads/camlink-wfp-lab on a fresh
GitHub-hosted Windows Server 2025 runner, not self-hosted. No live camera/phone,
VPN, third-party network endpoint, download/install or paid lab provisioning.
Missing WSL2 Ubuntu, Python in existing guest, cached matching Windows ServerCore
image, Windows Docker NAT, distinct private virtual host NICs, event collection,
exact BFE readback or actual two-peer baseline -> fail with UNCONFIRMED / no PASS.
No fallback to local loopback or mock. No auto pull, distro install or security change.
The runner creates one known-image process-isolated peer container (no port publish,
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
