import ipaddress, re, socket, sys
host, source, nonce = sys.argv[1:]
if not all(ipaddress.IPv4Address(x).is_private for x in (host, source)) or not re.fullmatch(r"[0-9a-f]{32}", nonce):
    raise SystemExit(2)
b = nonce.encode("ascii")
def attempt(kind, port):
    with socket.socket(socket.AF_INET, kind) as s:
        s.settimeout(3)
        s.bind((source, 0))
        local_port = s.getsockname()[1]
        try:
            if kind == socket.SOCK_STREAM:
                s.connect((host, port))
                s.sendall(b)
                data = b""
                while len(data) < len(b):
                    x = s.recv(len(b) - len(data))
                    if not x:
                        return "BAD", local_port
                    data += x
            else:
                s.connect((host, port))
                s.send(b)
                data = s.recv(64)
            return ("ALLOW" if data == b else "BAD"), local_port
        except (socket.timeout, ConnectionRefusedError):
            return "DENY", local_port
        except OSError:
            return "BAD", local_port
tcp,tport = attempt(socket.SOCK_STREAM, 51080)
udp,uport = attempt(socket.SOCK_DGRAM, 51082)
print(f"PEER TCP={tcp} UDP={udp} TPORT={tport} UPORT={uport}", flush=True)
