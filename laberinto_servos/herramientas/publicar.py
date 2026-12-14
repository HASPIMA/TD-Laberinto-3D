"""Publica un mensaje MQTT repetido a 10 Hz (sin librerías).
Uso: python3 publicar.py <tema> '<json>' [segundos]      (BROKER=broker.hivemq.com para otro broker)
Ej.: python3 publicar.py tecdigital/g7/laberinto/control '{"x":1,"y":0,"sw":1}' 3"""
import os, socket, sys, time
host = os.environ.get("BROKER", "broker.emqx.io")
tema, msg = sys.argv[1].encode(), sys.argv[2].encode()
seg = float(sys.argv[3]) if len(sys.argv) > 3 else 3
def largo(n):
    o = b""
    while True:
        d, n = n % 128, n // 128
        o += bytes([d | (128 if n else 0)])
        if not n: return o
s = socket.create_connection((host, 1883), timeout=5); cid = b"publicar-g7-%d" % os.getpid()
v = b"\x00\x04MQTT\x04\x02\x00\x3c" + len(cid).to_bytes(2, "big") + cid
s.send(b"\x10" + largo(len(v)) + v); s.recv(4)
t, n = time.time(), 0
while time.time() - t < seg:
    v = len(tema).to_bytes(2, "big") + tema + msg; s.send(b"\x30" + largo(len(v)) + v); n += 1; time.sleep(0.1)
s.send(b"\xe0\x00"); s.close(); print(f"publicados {n} en {tema.decode()} ({host})")
