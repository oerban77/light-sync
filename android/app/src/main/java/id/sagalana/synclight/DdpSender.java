package id.sagalana.synclight;

import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.InetAddress;

/** Pengirim frame RGB ke ESP32 lewat protokol DDP (UDP 4048). */
public class DdpSender {
    public static final int DDP_PORT = 4048;
    private DatagramSocket socket;
    private int seq = 0;

    public synchronized void send(String host, byte[] rgb) {
        if (host == null || host.length() == 0 || rgb == null) return;
        try {
            if (socket == null) socket = new DatagramSocket();
            InetAddress addr = InetAddress.getByName(host);
            seq = (seq + 1) & 0xFF;
            int offset = 0;
            while (offset < rgb.length) {
                int chunk = Math.min(1440, rgb.length - offset);
                boolean last = offset + chunk >= rgb.length;
                byte[] pkt = new byte[10 + chunk];
                pkt[0] = (byte) (last ? 0x01 : 0x00); // PUSH di paket terakhir
                pkt[1] = (byte) seq;
                pkt[2] = 0x0B; // tipe data RGB
                pkt[3] = 1;    // id
                pkt[4] = (byte) (offset >> 24);
                pkt[5] = (byte) (offset >> 16);
                pkt[6] = (byte) (offset >> 8);
                pkt[7] = (byte) offset;
                pkt[8] = (byte) (chunk >> 8);
                pkt[9] = (byte) chunk;
                System.arraycopy(rgb, offset, pkt, 10, chunk);
                socket.send(new DatagramPacket(pkt, pkt.length, addr, DDP_PORT));
                offset += chunk;
            }
        } catch (Exception ignored) {
            // UDP: frame berikutnya menggantikan yang hilang.
        }
    }
}
