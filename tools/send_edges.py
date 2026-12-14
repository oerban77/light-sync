#!/usr/bin/env python3
"""Kirim warna tepi gambar/layar ke SyncLightESP32 lewat DDP (UDP 4048).

Contoh:
  python send_edges.py --host 192.168.1.50 --test
  python send_edges.py --host 192.168.1.50 --image foto.jpg
  python send_edges.py --host 192.168.1.50 --screen --fps 30   (Windows)

Urutan LED: mulai pojok kiri-atas (dilihat dari depan TV), searah jarum jam:
atas kiri->kanan, kanan atas->bawah, bawah kanan->kiri, kiri bawah->atas.
Jumlah per sisi diatur dengan --top/--right/--bottom/--left.
"""
import argparse, colorsys, socket, struct, time

def boost(r, g, b, sat=1.35, gamma=1.6):
    h, s, v = colorsys.rgb_to_hsv(r / 255, g / 255, b / 255)
    s = min(1.0, s * sat)
    v = v ** (1.0 / gamma) if v > 0 else 0.0
    r2, g2, b2 = colorsys.hsv_to_rgb(h, s, v)
    return bytes((int(r2 * 255), int(g2 * 255), int(b2 * 255)))

def zone_avg(img, x0, y0, x1, y1):
    crop = img.crop((int(x0), int(y0), max(int(x1), int(x0) + 1), max(int(y1), int(y0) + 1)))
    px = list(crop.resize((1, 1)).getdata())[0]
    return boost(*px[:3])

def frame_from_image(img, counts, depth=0.08):
    img = img.convert("RGB")
    w, h = img.size
    top, right, bottom, left = counts
    out = bytearray()
    d = depth
    for i in range(top):     # atas, kiri -> kanan
        out += zone_avg(img, w * i / top, 0, w * (i + 1) / top, h * d)
    for i in range(right):   # kanan, atas -> bawah
        out += zone_avg(img, w * (1 - d), h * i / right, w, h * (i + 1) / right)
    for i in range(bottom):  # bawah, kanan -> kiri
        j = bottom - 1 - i
        out += zone_avg(img, w * j / bottom, h * (1 - d), w * (j + 1) / bottom, h)
    for i in range(left):    # kiri, bawah -> atas
        j = left - 1 - i
        out += zone_avg(img, 0, h * j / left, w * d, h * (j + 1) / left)
    return bytes(out)

def send_ddp(sock, host, data, seq):
    # DDP: header 10 byte, data RGB; PUSH di paket terakhir.
    offset = 0
    while offset < len(data) or offset == 0:
        chunk = data[offset:offset + 1440]
        last = offset + len(chunk) >= len(data)
        flags = 0x01 if last else 0x00
        header = struct.pack(">BBBBI H".replace(" ", ""), flags, seq & 0xFF, 0x0B, 1, offset, len(chunk))
        sock.sendto(header + chunk, (host, 4048))
        offset += len(chunk)
        if last:
            break

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--host", required=True, help="IP ESP32")
    ap.add_argument("--top", type=int, default=48)
    ap.add_argument("--right", type=int, default=24)
    ap.add_argument("--bottom", type=int, default=48)
    ap.add_argument("--left", type=int, default=24)
    ap.add_argument("--image")
    ap.add_argument("--screen", action="store_true")
    ap.add_argument("--test", action="store_true")
    ap.add_argument("--fps", type=float, default=30)
    args = ap.parse_args()
    counts = (args.top, args.right, args.bottom, args.left)
    n = sum(counts)
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    seq = 0

    if args.test:
        for name, rgb in [("merah", (255, 0, 0)), ("hijau", (0, 255, 0)), ("biru", (0, 0, 255))]:
            print(name)
            for _ in range(20):
                seq += 1
                send_ddp(sock, args.host, bytes(rgb) * n, seq)
                time.sleep(0.05)
        return

    from PIL import Image, ImageGrab
    while True:
        t0 = time.time()
        img = ImageGrab.grab() if args.screen else Image.open(args.image)
        img = img.resize((320, 180))
        seq += 1
        send_ddp(sock, args.host, frame_from_image(img, counts), seq)
        if not args.screen:
            break
        time.sleep(max(0, 1.0 / args.fps - (time.time() - t0)))

if __name__ == "__main__":
    main()
