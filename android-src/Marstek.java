package de.elektroautonews.balkonstrom;

import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.InetAddress;
import java.net.InetSocketAddress;
import java.net.SocketTimeoutException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * Marstek-Speicher ueber die lokale "Open API" auslesen (UDP, JSON, Port 30000), nur fuer den Bericht (Eugen 28.12.2026).
 * Nur lesend: Marstek.GetDevice (Suche), ES.GetStatus, EM.GetStatus und bei Geraeten mit Solareingang PV.GetStatus.
 *
 * Vorsicht (Quelle: github.com/taurgis/has-marstek-local-api, firmware_profile.py und docs/guide/limitations.md):
 * - Aeltere Firmware schaltet die Open API beim Abfragen ab oder setzt den Speicher zurueck: unter 150 nur die Suche, keine Werte.
 * - Venus C und Venus E 2.0: Abfragen stoeren die Verbindung zum eigenen Zaehler, deshalb dort nie Werte.
 * - Bat.GetStatus wird mit Ruecksetzungen in Verbindung gebracht: nie abfragen.
 * - Immer nur eine Anfrage zugleich, mit Pause dazwischen.
 * Der Speicher antwortet an seinen eigenen Port, nicht an unseren: Wir muessen selbst auf 30000 lauschen.
 * Ohne Android-Klassen, damit sich die Datei am PC pruefen laesst.
 */
final class Marstek {
    static final int PORT = 30000;

    static final class Geraet {
        String ip, name = "", version = "", sperre = "";                    // sperre: warum keine Werte gelesen wurden
        final Map<String, String> antworten = new LinkedHashMap<>();        // Befehl -> Rohantwort, "" = keine Antwort
    }

    private static final Pattern NAME = Pattern.compile("\"device\"\\s*:\\s*\"([^\"]{1,40})\"");
    private static final Pattern VER = Pattern.compile("\"ver\"\\s*:\\s*\"?([0-9]{1,6}(?:\\.[0-9]+)*)");

    /** Firmware-Stand: 1476 heisst 147.6, 1509 heisst 150.9. -1 = unbekannt. */
    static int stand(String ver) {
        try { int v = Integer.parseInt(ver.split("\\.")[0]); return v >= 1000 && v <= 1999 ? v / 10 : v; } catch (Exception e) { return -1; }
    }

    static String kurz(String name) { return name.toLowerCase(java.util.Locale.ROOT).replaceAll("[\\s_-]+", ""); }

    /** Leer = Werte duerfen gelesen werden. Erlaubt sind nur bekannte Modelle, alles andere nennt der Bericht nur beim Namen. */
    static String sperre(String name, String ver) {
        String n = kurz(name);
        if (n.startsWith("venusc") || n.equals("venuse") || n.startsWith("venuse2") || n.startsWith("vnse2") || n.startsWith("hmg")) return "zaehler";
        if (!(n.startsWith("venusa") || n.startsWith("venusd") || n.startsWith("venuse3") || n.startsWith("venusemini")
            || n.startsWith("vnsa") || n.startsWith("vnsd") || n.startsWith("vnse3") || n.startsWith("vnsem"))) return "modell";
        return stand(ver) >= 150 ? "" : "firmware";
    }

    static boolean mitSolar(String name) {
        String n = kurz(name);
        return n.startsWith("venusa") || n.startsWith("venusd") || n.startsWith("vnsa") || n.startsWith("vnsd");
    }

    /** Sucht per Rundruf und liest danach hoechstens vier Speicher nacheinander aus. Fehler nur, wenn der Port belegt ist. */
    static List<Geraet> lesen(String[] ziele, String eigeneIp, int port, int pause) throws java.io.IOException {
        Map<String, Geraet> da = new LinkedHashMap<>();
        try (DatagramSocket so = new DatagramSocket(null)) {
            so.setReuseAddress(true);
            so.setBroadcast(true);
            so.bind(new InetSocketAddress(port));
            int id = 7300 + (int) (System.nanoTime() % 1000);
            // Zweimal rufen: Im WLAN geht manche Antwort verloren
            for (int runde = 0; runde < 2; runde++) {
                id++;
                byte[] frage = ("{\"id\":" + id + ",\"method\":\"Marstek.GetDevice\",\"params\":{\"ble_mac\":\"0\"}}").getBytes(StandardCharsets.UTF_8);
                for (String z : ziele) if (z != null) try { so.send(new DatagramPacket(frage, frage.length, InetAddress.getByName(z), port)); } catch (Exception ignored) { }
                long ende = System.currentTimeMillis() + 2000;
                String[] von = new String[1];
                for (String t; (t = empfange(so, ende, null, eigeneIp, id, von)) != null; ) {
                    Matcher m = NAME.matcher(t);
                    if (!m.find() || da.containsKey(von[0])) continue;
                    Geraet g = new Geraet(); g.ip = von[0]; g.name = m.group(1);
                    Matcher v = VER.matcher(t); if (v.find()) g.version = v.group(1);
                    g.sperre = sperre(g.name, g.version);
                    da.put(g.ip, g);
                }
            }
            int nr = 0;
            for (Geraet g : da.values()) {
                if (!g.sperre.isEmpty() || nr++ >= 4) continue;
                List<String> befehle = new ArrayList<>();
                befehle.add("ES.GetStatus"); befehle.add("EM.GetStatus");
                if (mitSolar(g.name)) befehle.add("PV.GetStatus");
                for (String b : befehle) {
                    String t = null;
                    for (int versuch = 0; versuch < 2 && t == null; versuch++) {
                        schlaf(pause);
                        id++;
                        byte[] frage = ("{\"id\":" + id + ",\"method\":\"" + b + "\",\"params\":{\"id\":0}}").getBytes(StandardCharsets.UTF_8);
                        so.send(new DatagramPacket(frage, frage.length, InetAddress.getByName(g.ip), port));
                        t = empfange(so, System.currentTimeMillis() + 3000, g.ip, eigeneIp, id, new String[1]);
                    }
                    g.antworten.put(b, t == null ? "" : t);
                }
            }
        }
        return new ArrayList<>(da.values());
    }

    private static void schlaf(int ms) { try { Thread.sleep(ms); } catch (InterruptedException e) { Thread.currentThread().interrupt(); } }

    /** Naechste passende Antwort bis zum Zeitpunkt ende, sonst null. Das eigene Echo und fremde Anfragen zaehlen nicht. */
    private static String empfange(DatagramSocket so, long ende, String nurVon, String eigeneIp, int id, String[] von) throws java.io.IOException {
        byte[] puffer = new byte[4096];
        Pattern passt = Pattern.compile("\"id\"\\s*:\\s*\"?" + id + "\\b");
        for (long rest; (rest = ende - System.currentTimeMillis()) > 0; ) {
            so.setSoTimeout((int) Math.max(1, rest));
            DatagramPacket p = new DatagramPacket(puffer, puffer.length);
            try { so.receive(p); } catch (SocketTimeoutException e) { return null; }
            String ip = p.getAddress().getHostAddress(), t = new String(p.getData(), 0, p.getLength(), StandardCharsets.UTF_8).trim();
            if (ip.equals(eigeneIp) || nurVon != null && !ip.equals(nurVon) || t.contains("\"method\"") || !passt.matcher(t).find()) continue;
            von[0] = ip;
            return t;
        }
        return null;
    }
}
