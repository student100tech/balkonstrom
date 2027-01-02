package de.elektroautonews.balkonstrom;

import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.InetSocketAddress;
import java.net.Socket;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * Speicher mit eigener Schnittstelle im WLAN (Eugen 2.1.2027): EcoFlow STREAM 5000 (Modbus TCP), AECC-Technik (Sunpura, Lunergy ...),
 * Indevolt und SunEnergyXT 500. Nur lesen, hier wird nur geholt; gerechnet wird in index.html (fremdRechnen). Quellen, Regeln und
 * dieselben Fragen stehen in firmware/pvmonitor/fremd.h. An keinem Geraet geprueft. Ohne Android, damit es am PC laeuft.
 */
final class Fremd {
    /** Antwort eines Geraets: Name, dazu Register (EcoFlow) oder der Text, wie er kam. */
    static final class Fund {
        final String name; String text; final Map<Integer, int[]> r = new LinkedHashMap<>();
        Fund(String name, String text) { this.name = name; this.text = text; }
    }
    private Fremd() { }

    // ---------- HTTP ----------
    private static String http(String url, int verbindenMs, int lesenMs, boolean post) throws IOException {
        HttpURLConnection c = (HttpURLConnection) new URL(url).openConnection();
        try {
            c.setConnectTimeout(verbindenMs); c.setReadTimeout(lesenMs);
            if (post) { c.setRequestMethod("POST"); c.setDoOutput(true); c.setFixedLengthStreamingMode(0); c.getOutputStream().close(); }
            if (c.getResponseCode() != 200) return "";
            ByteArrayOutputStream o = new ByteArrayOutputStream(); byte[] b = new byte[4096]; int n;
            try (InputStream in = c.getInputStream()) { while ((n = in.read(b)) > 0 && o.size() < 32768) o.write(b, 0, n); }
            return new String(o.toByteArray(), StandardCharsets.UTF_8);
        } finally { c.disconnect(); }
    }

    // ---------- SunEnergyXT ----------
    static Fund sun(String ip, int verbindenMs, int lesenMs) {
        try {
            String t = http("http://" + ip + "/read", verbindenMs, lesenMs, false);
            if (!t.contains("\"reported\"") || !t.contains("\"SC\"") || !t.contains("\"BP\"")) return null;
            Matcher m = Pattern.compile("\"PK\"\\s*:\\s*\"?(\\d+)").matcher(t);
            return m.find() ? new Fund(m.group(1).equals("2") ? "SunEnergyXT 500 Pro" : "SunEnergyXT 500", t) : null;
        } catch (Exception e) { return null; }
    }

    // ---------- Indevolt ----------
    private static final Map<String, String> IND_NAME = new ConcurrentHashMap<>();
    static String indName(String t) {
        int d = t.indexOf("\"device\""); if (d < 0 || t.indexOf("\"fw\"", d) < 0) return null;
        Matcher m = Pattern.compile("\"type\"\\s*:\\s*\"([^\"]{1,23})\"").matcher(t); if (!m.find(d)) return null;
        String typ = m.group(1); int zahl = 0;
        for (Matcher z = Pattern.compile("\\d{1,6}").matcher(typ); z.find(); ) zahl = Math.max(zahl, Integer.parseInt(z.group()));
        if (typ.contains("G2-SE")) zahl = 1200;
        return "Indevolt" + (typ.contains("SF") ? " SolidFlex" : typ.contains("PF") ? " PowerFlex" : "") + (zahl >= 1000 && zahl <= 9999 ? " " + zahl : "");
    }
    static Fund indevolt(String ip, int verbindenMs, int lesenMs, boolean nurErkennen) {
        try {
            String name = IND_NAME.get(ip);
            if (name == null || nurErkennen) {
                name = indName(http("http://" + ip + ":8080/rpc/Sys.GetConfig", verbindenMs, lesenMs, false));
                if (name == null) return null;
                IND_NAME.put(ip, name);
                if (nurErkennen) return new Fund(name, "");
                Thread.sleep(1000);                          // hoechstens eine Frage je Sekunde
            }
            String t = http("http://" + ip + ":8080/rpc/Indevolt.GetData?config=%7B%22t%22%3A%5B1501%2C1664%2C1665%2C1666%2C1667%2C2101%2C2108%2C667%2C6000%2C6001%2C6002%2C6105%2C142%2C11005%2C7600%5D%7D", verbindenMs, lesenMs, true);
            return t.contains("\"6002\"") ? new Fund(name, t) : null;
        } catch (Exception e) { return null; }
    }

    // ---------- AECC ----------
    static final String AECC_NAME = "Speicher (AECC)";
    /** Das Geraet nimmt nur eine Verbindung an: eine je Adresse, sie bleibt zwischen zwei Fragen offen. */
    private static final class Leitung { Socket so; InputStream in; int nr, leer; long zuletzt; final StringBuilder rest = new StringBuilder(); }
    private static final Map<String, Leitung> LEITUNG = new ConcurrentHashMap<>();
    private static final long AECC_RUHE = 20000;             // so lange nicht gebraucht (App im Hintergrund): freigeben, damit das Display herankommt
    private static Thread waechter;
    private static void zu(Leitung l) { try { if (l.so != null) l.so.close(); } catch (IOException ignored) { } l.so = null; l.in = null; l.leer = 0; l.rest.setLength(0); }
    private static synchronized void wachen() {
        if (waechter != null && waechter.isAlive()) return;
        waechter = new Thread(() -> {
            try {
                for (boolean offen = true; offen; ) {
                    Thread.sleep(5000); offen = false;
                    for (Leitung l : LEITUNG.values()) synchronized (l) { if (l.so == null) continue; if (System.nanoTime() / 1000000 - l.zuletzt > AECC_RUHE) zu(l); else offen = true; }
                }
            } catch (InterruptedException ignored) { }
        });
        waechter.setDaemon(true); waechter.start();
    }
    /** Ende des ersten vollstaendigen JSON-Objekts in s, 0 = noch nicht vollstaendig, -1 = kein JSON. */
    static int jsonEnde(CharSequence s) {
        int i = 0, tief = 0; boolean text = false, flucht = false;
        while (i < s.length() && s.charAt(i) <= ' ') i++;
        if (i == s.length()) return 0;
        if (s.charAt(i) != '{') return -1;
        for (; i < s.length(); i++) {
            char z = s.charAt(i);
            if (text) { if (flucht) flucht = false; else if (z == '\\') flucht = true; else if (z == '"') text = false; }
            else if (z == '"') text = true; else if (z == '{') tief++; else if (z == '}' && --tief == 0) return i + 1;
        }
        return 0;
    }
    static Fund aecc(String ip, int verbindenMs, int lesenMs) {
        Leitung l = LEITUNG.computeIfAbsent(ip, k -> new Leitung());
        synchronized (l) {
            boolean bekannt = l.so != null;
            try {
                if (l.so == null) {
                    l.so = new Socket(); l.so.connect(new InetSocketAddress(ip, 8080), verbindenMs); l.in = l.so.getInputStream();
                }
                l.zuletzt = System.nanoTime() / 1000000; wachen();
                int nr = ++l.nr;
                OutputStream out = l.so.getOutputStream();
                out.write(("{\"Get\":\"EnergyParameter\",\"SerialNumber\":" + nr + ",\"CommandSource\":\"HA\"}\n").getBytes(StandardCharsets.UTF_8)); out.flush();
                byte[] b = new byte[4096]; long ende = System.nanoTime() / 1000000 + lesenMs;
                while (true) {
                    int e = jsonEnde(l.rest);
                    if (e < 0) throw new IOException("kein JSON");
                    if (e > 0) {
                        String t = l.rest.substring(0, e); l.rest.delete(0, e);
                        Matcher m = Pattern.compile("\"SerialNumber\"\\s*:\\s*\"?(\\d+)").matcher(t);
                        if (!t.contains("\"SSumInfoList\"") || (m.find() && Integer.parseInt(m.group(1)) != nr)) continue;   // Antwort auf eine aeltere Frage
                        l.leer = 0; return new Fund(AECC_NAME, t);
                    }
                    long noch = ende - System.nanoTime() / 1000000;
                    if (noch <= 0 || l.rest.length() > 32768) throw new java.net.SocketTimeoutException();
                    l.so.setSoTimeout((int) noch);
                    int n = l.in.read(b); if (n < 0) throw new IOException("geschlossen");
                    l.rest.append(new String(b, 0, n, StandardCharsets.UTF_8));
                }
            } catch (java.net.SocketTimeoutException e) {
                if (!bekannt || ++l.leer >= 3) zu(l);        // einmal keine Antwort ist noch kein Grund, neu zu verbinden
                return null;
            } catch (Exception e) { zu(l); return null; }
        }
    }

    // ---------- EcoFlow ----------
    private static final int[][] ECO_REG = { { 40519, 9 }, { 48453, 8 } }, ECO_LANGSAM = { { 40552, 2 }, { 48705, 2 }, { 44097, 1 } };   // wie EF_BLOCK, EF_LANGSAM
    private static final Map<String, Object[]> ECO_MERK = new ConcurrentHashMap<>();   // ip -> Zeit, langsame Register
    private static final Map<String, String> ECO_NAME = new ConcurrentHashMap<>();
    private static String text(int[] r) { StringBuilder t = new StringBuilder(); for (int v : r) for (int z : new int[] { v >> 8, v & 255 }) if (z > 32 && z < 127) t.append((char) z); return t.toString(); }
    static String ecoName(String nr, String marke) {
        return nr.startsWith("ES21") ? "EcoFlow STREAM 5000" : nr.startsWith("ES22") ? "EcoFlow STREAM AC 5000" : marke.toLowerCase(java.util.Locale.ROOT).startsWith("ecoflow") ? "EcoFlow" : null;
    }
    static int[] modbus(OutputStream out, DataInputStream in, int start, int count) throws IOException {
        out.write(new byte[] { 0, 1, 0, 0, 0, 6, 1, 3, (byte) (start >> 8), (byte) start, (byte) (count >> 8), (byte) count }); out.flush();
        byte[] k = new byte[8]; in.readFully(k);
        if (k[2] != 0 || k[3] != 0) throw new IOException("kein Modbus");
        if ((k[7] & 0xFF) == 0x83) { in.readUnsignedByte(); return new int[0]; }
        if (k[7] != 3 || in.readUnsignedByte() != 2 * count) throw new IOException("unerwartete Antwort");
        int[] r = new int[count]; for (int i = 0; i < count; i++) r[i] = in.readUnsignedShort();
        return r;
    }
    static Fund eco(String ip, int verbindenMs, int lesenMs, boolean nurErkennen) {
        try (Socket so = new Socket()) {
            if (nurErkennen) Thread.sleep(300);              // die Verbindung davor erst loslassen
            so.connect(new InetSocketAddress(ip, 502), verbindenMs); so.setSoTimeout(lesenMs);
            OutputStream out = so.getOutputStream(); DataInputStream in = new DataInputStream(so.getInputStream());
            String name = nurErkennen ? null : ECO_NAME.get(ip);
            if (name == null) {                              // die Seriennummer nur fuer das Modell, sie bleibt hier
                name = ecoName(text(modbus(out, in, 40004, 8)), text(modbus(out, in, 40015, 8)));
                if (name == null) return null;
                ECO_NAME.put(ip, name);
            }
            Fund f = new Fund(name, "");
            if (nurErkennen) return f;
            for (int[] b : ECO_REG) { int[] w = modbus(out, in, b[0], b[1]); if (w.length == b[1]) f.r.put(b[0], w); }
            long jetzt = System.nanoTime() / 1000000; Object[] alt = ECO_MERK.get(ip);
            @SuppressWarnings("unchecked") Map<Integer, int[]> l = alt == null ? new LinkedHashMap<>() : (Map<Integer, int[]>) alt[1];
            if (alt == null || jetzt >= (Long) alt[0]) {
                try { for (int[] b : ECO_LANGSAM) { int[] w = modbus(out, in, b[0], b[1]); if (w.length == b[1]) l.put(b[0], w); } } catch (IOException ignored) { }
                ECO_MERK.put(ip, new Object[] { jetzt + 60000, l });
            }
            f.r.putAll(l);
            return f;
        } catch (Exception e) { return null; }
    }
}
