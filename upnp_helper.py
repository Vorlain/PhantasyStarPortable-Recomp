import socket, urllib.request, xml.etree.ElementTree as ET, sys

port = int(sys.argv[1]) if len(sys.argv) > 1 else 27321
proto = "TCP"

def get_lan_ip():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect(("8.8.8.8", 80))
        return s.getsockname()[0]
    except Exception:
        return "127.0.0.1"
    finally:
        s.close()

def get_public_ip():
    try:
        return urllib.request.urlopen("https://ipify.org", timeout=3).read().decode().strip()
    except Exception:
        return "Unavailable"

def upnp_forward(internal_ip, ext_port):
    msg = (
        'M-SEARCH * HTTP/1.1\r\n'
        'HOST: 239.255.255.250:1900\r\n'
        'ST: urn:schemas-upnp-org:device:InternetGatewayDevice:1\r\n'
        'MAN: "ssdp:discover"\r\n'
        'MX: 2\r\n\r\n'
    ).encode()
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM, socket.IPPROTO_UDP)
    sock.settimeout(2.5)
    sock.sendto(msg, ("239.255.255.250", 1900))
    loc = None
    try:
        while True:
            data, _ = sock.recvfrom(4096)
            for line in data.decode(errors="ignore").splitlines():
                if line.lower().startswith("location:"):
                    loc = line.split(":", 1)[1].strip()
                    break
            if loc:
                break
    except socket.timeout:
        pass
    finally:
        sock.close()
    if not loc:
        return False, "No UPnP router responded (use ZeroTier or forward TCP " + str(ext_port) + " manually)."
    xml_data = urllib.request.urlopen(loc, timeout=3).read()
    root = ET.fromstring(xml_data)
    base = loc.split("/", 3)[:3]
    base_url = "/".join(base)
    ctrl_url = None
    for svc in root.iter():
        if svc.tag.endswith("serviceType") and "WANIPConnection" in (svc.text or ""):
            parent = None
            for p in root.iter():
                if svc in list(p):
                    parent = p
                    break
            if parent is not None:
                for c in parent:
                    if c.tag.endswith("controlURL"):
                        ctrl_url = c.text if c.text.startswith("http") else base_url + c.text
                        break
        if ctrl_url:
            break
    if not ctrl_url:
        return False, "UPnP WANIPConnection service not found on router."
    soap = f'''<?xml version="1.0"?>
<s:Envelope xmlns:s="http://xmlsoap.org" s:encodingStyle="http://xmlsoap.org">
  <s:Body>
    <u:AddPortMapping xmlns:u="urn:schemas-upnp-org:service:WANIPConnection:1">
      <NewRemoteHost></NewRemoteHost>
      <NewExternalPort>{ext_port}</NewExternalPort>
      <NewProtocol>{proto}</NewProtocol>
      <NewInternalPort>{ext_port}</NewInternalPort>
      <NewInternalClient>{internal_ip}</NewInternalClient>
      <NewEnabled>1</NewEnabled>
      <NewPortMappingDescription>PhantasyStarPortable</NewPortMappingDescription>
      <NewLeaseDuration>0</NewLeaseDuration>
    </u:AddPortMapping>
  </s:Body>
</s:Envelope>'''.encode("utf-8")
    req = urllib.request.Request(ctrl_url, data=soap, headers={
        "Content-Type": 'text/xml; charset="utf-8"',
        "SOAPAction": '"urn:schemas-upnp-org:service:WANIPConnection:1#AddPortMapping"'
    })
    urllib.request.urlopen(req, timeout=3).read()
    return True, f"UPnP forwarded TCP {ext_port} -> {internal_ip}:{ext_port}"

lan = get_lan_ip()
pub = get_public_ip()
ok, info = upnp_forward(lan, port)
print(f"LAN_IP={lan}")
print(f"PUBLIC_IP={pub}")
print(f"UPNP_OK={ok}")
print(f"MSG={info}")
