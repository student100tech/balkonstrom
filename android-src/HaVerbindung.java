package de.elektroautonews.balkonstrom;

import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.InetAddress;
import java.net.InetSocketAddress;
import java.net.ServerSocket;
import java.net.Socket;
import java.net.SocketTimeoutException;
import java.net.URI;
import java.net.URL;
import java.net.URLDecoder;
import java.net.URLEncoder;
import java.nio.charset.StandardCharsets;
import java.security.SecureRandom;
import java.util.Arrays;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Iterator;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.TreeSet;
import javax.net.ssl.SSLSocketFactory;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

/**
 * Verbindung zu Home Assistant, ohne Android-Klassen. Quellen: developers.home-assistant.io (auth_api, api/websocket) und der Quellcode
 * von Home Assistant (components/auth, energy, websocket_api). Benutzte Befehle, alle nur lesend: energy/get_prefs, get_states,
 * subscribe_entities, ping. Einzige Ausnahme ist display(): text.set_value auf die Textfelder unseres eigenen Displays.
 */
class HaVerbindung {

    /** art: abgemeldet, zeit, abbruch, netz, fremd */
    static class Fehler extends IOException {
        final String art;
        Fehler(String art, String text) { super(text); this.art = art; }
    }

    // ---------- Zugang ----------
    private String url = "", client = "", dauer = "";        // dauer: der langlebige Teil (refresh_token), nur er wird gespeichert
    private String kurz = "";                                 // access_token, gilt eine halbe Stunde
    private long kurzBis = 0;
    private final Object zugangSperre = new Object();

    void laden(JSONObject o) {
        synchronized (zugangSperre) { url = o.optString("url"); client = o.optString("client"); dauer = o.optString("dauer"); kurz = ""; }
    }
    /** null: nicht angemeldet. */
    JSONObject zugang() {
        synchronized (zugangSperre) {
            if (dauer.isEmpty() || url.isEmpty()) return null;
            try { return new JSONObject().put("url", url).put("client", client).put("dauer", dauer); } catch (JSONException e) { return null; }
        }
    }
    String url() { synchronized (zugangSperre) { return url; } }

    private static String q(String s) {
        try { return URLEncoder.encode(s, "UTF-8"); } catch (java.io.UnsupportedEncodingException e) { throw new IllegalStateException(e); }
    }

    private static JSONObject senden(String adresse, String rumpf, int[] status) throws IOException {
        HttpURLConnection c = (HttpURLConnection) new URL(adresse).openConnection();
        try {
            c.setConnectTimeout(5000);
            c.setReadTimeout(10000);
            c.setInstanceFollowRedirects(false);              // Zugangsdaten nie an eine andere Adresse weiterreichen
            c.setRequestMethod("POST");
            c.setDoOutput(true);
            c.setRequestProperty("Content-Type", "application/x-www-form-urlencoded");
            c.getOutputStream().write(rumpf.getBytes(StandardCharsets.UTF_8));
            status[0] = c.getResponseCode();
            InputStream in = status[0] < 400 ? c.getInputStream() : c.getErrorStream();
            String t = in == null ? "" : lies(in, 65536);
            try { return new JSONObject(t); } catch (JSONException e) { return new JSONObject(); }
        } finally { c.disconnect(); }
    }

    private static String lies(InputStream in, int max) throws IOException {
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        byte[] b = new byte[4096];
        int n;
        while (o.size() < max && (n = in.read(b, 0, Math.min(b.length, max - o.size()))) > 0) o.write(b, 0, n);
        return o.toString("UTF-8");
    }

    void anmelden(String neueUrl, String neuerClient, String code) throws IOException {
        int[] st = new int[1];
        JSONObject r = senden(neueUrl + "/auth/token", "grant_type=authorization_code&code=" + q(code) + "&client_id=" + q(neuerClient), st);
        if (st[0] != 200 || r.optString("refresh_token").isEmpty()) throw new Fehler("fremd", "Anmeldung abgelehnt (" + st[0] + ")");
        schliessen();
        abmelden();                                           // einen frueheren Zugang nicht liegen lassen
        synchronized (zugangSperre) {
            url = neueUrl; client = neuerClient; dauer = r.optString("refresh_token");
            kurz = r.optString("access_token"); kurzBis = System.nanoTime() + (r.optLong("expires_in", 1800) - 60) * 1000000000L;
        }
    }

    private String token() throws IOException { return token(url()); }
    private String token(String wo) throws IOException {
        synchronized (zugangSperre) {
            if (dauer.isEmpty()) throw new Fehler("abgemeldet", "nicht angemeldet");
            if (wo.equals(url) && !kurz.isEmpty() && System.nanoTime() - kurzBis < 0) return kurz;
            int[] st = new int[1];
            JSONObject r = senden(wo + "/auth/token", "grant_type=refresh_token&refresh_token=" + q(dauer) + "&client_id=" + q(client), st);
            if (st[0] == 400 || st[0] == 401 || st[0] == 403) throw new Fehler("abgemeldet", "Zugang gilt nicht mehr (" + st[0] + ")");
            if (st[0] != 200 || r.optString("access_token").isEmpty()) throw new Fehler("netz", "Home Assistant antwortet mit " + st[0]);
            kurz = r.optString("access_token"); kurzBis = System.nanoTime() + (r.optLong("expires_in", 1800) - 60) * 1000000000L;
            return kurz;
        }
    }

    void abmelden() {
        schliessen();
        String u, d;
        synchronized (zugangSperre) { u = url; d = dauer; dauer = kurz = client = url = ""; }
        if (d.isEmpty()) return;
        try { senden(u + "/auth/revoke", "token=" + q(d), new int[1]); } catch (IOException ignored) { }
    }

    void umziehen(String neu) throws IOException {
        if (neu.equals(url())) return;
        synchronized (zugangSperre) { kurz = ""; token(neu); url = neu; }
        schliessen();
    }

    /** Eingabe des Nutzers: 192.168.1.5, 192.168.1.5:8123, homeassistant.local oder eine ganze Adresse. */
    static String suche(String e) {
        e = e.trim().replaceAll("/+$", "");
        if (e.matches("(?i)https?://.+")) {
            URI u;
            try { u = URI.create(e); } catch (IllegalArgumentException x) { return null; }
            if (u.getHost() == null) return null;
            String b = u.getScheme().toLowerCase(java.util.Locale.ROOT) + "://" + u.getHost() + (u.getPort() > 0 ? ":" + u.getPort() : "");
            try { return frage(b) ? b : null; } catch (javax.net.ssl.SSLException x) { return b; } catch (IOException x) { return null; }
        }
        int d = e.lastIndexOf(':'), port = 8123;
        if (d > 0) { try { port = Integer.parseInt(e.substring(d + 1)); e = e.substring(0, d); } catch (NumberFormatException x) { return null; } }
        return e.matches("[A-Za-z0-9.-]+") && port > 0 && port < 65536 ? probiere(e, port) : null;
    }

    private static boolean frage(String u) throws IOException {
        HttpURLConnection c = (HttpURLConnection) new URL(u + "/manifest.json").openConnection();
        try {
            c.setConnectTimeout(1500);
            c.setReadTimeout(3000);
            c.setInstanceFollowRedirects(false);
            return c.getResponseCode() == 200 && lies(c.getInputStream(), 65536).contains("Home Assistant");
        } finally { c.disconnect(); }
    }

    /** Steht dort ein Home Assistant? Liefert die Adresse mit http oder https, sonst null. */
    static String probiere(String ip, int port) {
        for (String s : new String[] { "http", "https" }) {
            String u = s + "://" + ip + ":" + port;
            try {
                if (frage(u)) return u;
            } catch (javax.net.ssl.SSLException e) {
                return s.equals("https") ? u : null;          // selbst ausgestelltes Zertifikat: gefunden, der Hinweis folgt beim Anmelden
            } catch (Exception e) {
                if (e instanceof java.net.ConnectException || e instanceof SocketTimeoutException || e instanceof java.net.UnknownHostException) return null;
            }
        }
        return null;
    }

    // ---------- Anmeldung im Browser ----------
    /** Empfaenger auf 127.0.0.1: nimmt nur die Rueckkehr mit der richtigen Kennung an. */
    static class Anmeldung {
        final String client;
        private final String url, kennung, titel, text;
        private final ServerSocket server;
        private volatile boolean aus, code;

        Anmeldung(String url, String titel, String text) throws IOException {
            this.url = url; this.titel = titel; this.text = text;
            server = new ServerSocket(0, 8, InetAddress.getByAddress(new byte[] { 127, 0, 0, 1 }));
            client = "http://127.0.0.1:" + server.getLocalPort() + "/";
            byte[] z = new byte[24];
            new SecureRandom().nextBytes(z);
            StringBuilder s = new StringBuilder();
            for (byte b : z) s.append(String.format("%02x", b & 255));
            kennung = s.toString();
        }
        String seite() { return url + "/auth/authorize?response_type=code&client_id=" + q(client) + "&redirect_uri=" + q(client) + "&state=" + kennung; }
        boolean hatCode() { return code; }
        void abbrechen() { aus = true; try { server.close(); } catch (IOException ignored) { } }

        String warten(int ms) throws IOException {
            long ende = System.nanoTime() + ms * 1000000L;
            while (true) {
                long rest = (ende - System.nanoTime()) / 1000000;
                if (rest <= 0) throw new Fehler("zeit", "keine Anmeldung");
                try {
                    server.setSoTimeout((int) rest);
                    try (Socket s = server.accept()) {
                        s.setSoTimeout(3000);                 // der Browser oeffnet manchmal Verbindungen auf Vorrat, ohne etwas zu schicken
                        String zeile = ersteZeile(s.getInputStream());
                        String c = codeAus(zeile, kennung);
                        antworte(s.getOutputStream(), c != null);
                        if (c != null) { code = true; return c; }
                    }
                } catch (SocketTimeoutException e) {          // Vorratsverbindung oder Zeit um
                } catch (IOException e) {
                    if (aus || server.isClosed()) throw new Fehler("abbruch", "abgebrochen");
                }
            }
        }
        private static String ersteZeile(InputStream in) throws IOException {
            StringBuilder b = new StringBuilder();
            int z, nl = 0;
            String erste = null;
            for (int n = 0; n < 16384 && (z = in.read()) >= 0; n++) {       // bis zum Ende der Kopfzeilen lesen, sonst bricht der Browser ab
                if (z == '\n') { if (erste == null) erste = b.toString(); if (++nl == 2) break; }
                else if (z != '\r') { nl = 0; if (erste == null) b.append((char) z); }
            }
            return erste == null ? "" : erste;
        }
        static String codeAus(String zeile, String kennung) {
            String[] t = zeile.split(" ");
            if (t.length < 2 || !t[0].equals("GET") || !t[1].startsWith("/?")) return null;
            String c = null, k = null;
            try {
                for (String p : t[1].substring(2).split("&")) {
                    int g = p.indexOf('=');
                    if (g < 0) continue;
                    String w = URLDecoder.decode(p.substring(g + 1), "UTF-8");
                    if (p.startsWith("code=")) c = w; else if (p.startsWith("state=")) k = w;
                }
            } catch (Exception e) { return null; }
            return c != null && !c.isEmpty() && kennung.equals(k) ? c : null;
        }
        private void antworte(OutputStream o, boolean gut) throws IOException {
            String h = gut ? "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'><title>" + esc(titel) + "</title>"
                + "<body style='margin:0;min-height:100vh;display:flex;align-items:center;justify-content:center;background:#0b0d12;color:#f2f4f8;font:18px/1.5 sans-serif;text-align:center'>"
                + "<div style='padding:24px'><div style='font-size:56px;color:#5ED3A5'>&#10003;</div><p>" + esc(text) + "</p></div>" : "";
            byte[] b = h.getBytes(StandardCharsets.UTF_8);
            o.write(("HTTP/1.1 " + (gut ? "200 OK" : "404 Not Found") + "\r\nContent-Type: text/html; charset=utf-8\r\nCache-Control: no-store\r\nReferrer-Policy: no-referrer\r\nContent-Length: "
                + b.length + "\r\nConnection: close\r\n\r\n").getBytes(StandardCharsets.US_ASCII));
            o.write(b);
            o.flush();
        }
        private static String esc(String s) { return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;"); }
    }

    // ---------- WebSocket (RFC 6455), nur was hier noetig ist ----------
    static class Ws implements AutoCloseable {
        private static final int MAX = 48 << 20;              // get_states ist in grossen Haeusern einige MB gross
        private final Socket so;
        private final DataInputStream in;
        private final OutputStream out;
        private final SecureRandom zufall = new SecureRandom();

        Ws(String url, int ms) throws IOException {
            URI u = URI.create(url);
            boolean tls = "https".equals(u.getScheme());
            int port = u.getPort() > 0 ? u.getPort() : tls ? 443 : 80;
            Socket s = new Socket();
            try {
                s.connect(new InetSocketAddress(u.getHost(), port), ms);
                s.setSoTimeout(ms);
                s.setTcpNoDelay(true);
                if (tls) {
                    javax.net.ssl.SSLSocket t = (javax.net.ssl.SSLSocket) ((SSLSocketFactory) SSLSocketFactory.getDefault()).createSocket(s, u.getHost(), port, true);
                    javax.net.ssl.SSLParameters sp = t.getSSLParameters();
                    sp.setEndpointIdentificationAlgorithm("HTTPS");       // sonst prueft ein Socket den Namen im Zertifikat nicht
                    t.setSSLParameters(sp);
                    t.startHandshake();
                    s = t;
                }
                so = s;
                in = new DataInputStream(new java.io.BufferedInputStream(s.getInputStream(), 16384));
                out = s.getOutputStream();
                out.write(("GET /api/websocket HTTP/1.1\r\nHost: " + u.getHost() + ":" + port + "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                    + "Sec-WebSocket-Key: UFYtTW9uaXRvci0yMDI3IQ==\r\nSec-WebSocket-Version: 13\r\n\r\n").getBytes(StandardCharsets.US_ASCII));
                StringBuilder k = new StringBuilder();
                while (k.length() < 8192 && k.indexOf("\r\n\r\n") < 0) { int z = in.read(); if (z < 0) break; k.append((char) z); }
                if (!k.toString().startsWith("HTTP/1.1 101")) throw new Fehler("fremd", "kein WebSocket: " + k.toString().split("\r\n")[0]);
            } catch (IOException | RuntimeException e) { try { s.close(); } catch (IOException ignored) { } throw e; }
        }
        void frist(int ms) throws IOException { so.setSoTimeout(ms); }

        private synchronized void rahmen(int art, byte[] d) throws IOException {
            ByteArrayOutputStream o = new ByteArrayOutputStream(d.length + 14);
            o.write(0x80 | art);
            if (d.length < 126) o.write(0x80 | d.length);
            else if (d.length < 65536) { o.write(0x80 | 126); o.write(d.length >> 8); o.write(d.length); }
            else { o.write(0x80 | 127); for (int i = 56; i >= 0; i -= 8) o.write((int) ((long) d.length >> i)); }
            byte[] m = new byte[4];
            zufall.nextBytes(m);
            o.write(m, 0, 4);
            for (int i = 0; i < d.length; i++) o.write(d[i] ^ m[i & 3]);
            out.write(o.toByteArray());
            out.flush();
        }
        void senden(JSONObject j) throws IOException { rahmen(1, j.toString().getBytes(StandardCharsets.UTF_8)); }

        /** Naechste Nachricht; mehrere auf einmal kommen bei Home Assistant als JSON-Liste. */
        String empfangen() throws IOException {
            ByteArrayOutputStream ganz = null;
            while (true) {
                int a = in.readUnsignedByte(), b = in.readUnsignedByte(), art = a & 15;
                long n = b & 127;
                if (n == 126) n = in.readUnsignedShort(); else if (n == 127) n = in.readLong();
                if ((b & 128) != 0 || (a & 0x70) != 0 || n < 0 || n > MAX || (ganz != null && ganz.size() + n > MAX)) throw new Fehler("fremd", "unerwarteter Rahmen");
                byte[] d = new byte[(int) n];
                in.readFully(d);
                if (art == 8) throw new Fehler("netz", "Verbindung beendet");
                if (art == 9) { rahmen(10, d); continue; }
                if (art == 10) continue;
                boolean letzter = (a & 128) != 0;
                if (ganz == null && letzter) return new String(d, StandardCharsets.UTF_8);
                if (ganz == null) ganz = new ByteArrayOutputStream();
                ganz.write(d, 0, d.length);
                if (letzter) return ganz.toString("UTF-8");
            }
        }
        @Override public void close() { try { so.close(); } catch (IOException ignored) { } }
    }

    /** Verbindet und meldet sich an. version[0] bekommt die Version von Home Assistant. */
    private Ws verbinden(String[] version) throws IOException {
        for (int versuch = 0; ; versuch++) {
            String t = token();
            Ws w = new Ws(url(), 6000);
            try {
                JSONObject j = new JSONObject(w.empfangen());
                if (!j.optString("type").equals("auth_required")) throw new Fehler("fremd", "unerwartete Antwort");
                w.senden(new JSONObject().put("type", "auth").put("access_token", t));
                j = new JSONObject(w.empfangen());
                if (j.optString("type").equals("auth_ok")) { version[0] = j.optString("ha_version"); return w; }
                w.close();
                synchronized (zugangSperre) { kurz = ""; }    // einmal mit frischem Zugang, z. B. nach einem Neustart von Home Assistant
                if (versuch > 0) throw new Fehler("abgemeldet", "Zugang abgelehnt");
            } catch (JSONException e) { w.close(); throw new Fehler("fremd", "unverstaendliche Antwort"); }
            catch (IOException e) { w.close(); throw e; }
        }
    }

    /** Antwort auf genau diesen Befehl; null, wenn Home Assistant ihn ablehnt. */
    private static Object frage(Ws w, int id, JSONObject befehl) throws IOException, JSONException {
        w.senden(befehl.put("id", id));
        for (int i = 0; i < 1000; i++) {
            String s = w.empfangen().trim();
            JSONArray l = s.startsWith("[") ? new JSONArray(s) : new JSONArray().put(new JSONObject(s));
            for (int k = 0; k < l.length(); k++) {
                JSONObject j = l.getJSONObject(k);
                if (j.optInt("id") == id && j.optString("type").equals("result")) return j.optBoolean("success") ? j.opt("result") : null;
            }
        }
        throw new Fehler("fremd", "keine Antwort");
    }

    // ---------- Auswahl ----------
    private static final Set<String> EINHEIT = new HashSet<>(Arrays.asList("W", "kW", "MW", "%", "Wh", "kWh"));

    JSONObject auswahl() throws IOException {
        String[] v = { "" };
        try (Ws w = verbinden(v)) {
            w.frist(20000);
            Object prefs = frage(w, 1, new JSONObject().put("type", "energy/get_prefs"));
            Object alle = frage(w, 2, new JSONObject().put("type", "get_states"));
            Map<String, String> woher = new HashMap<>();              // Anbindung je Wert, damit alte oder doppelte Geraete auffallen (Hans, 1.1.2027)
            try {
                Object reg = frage(w, 3, new JSONObject().put("type", "config/entity_registry/list_for_display"));
                JSONArray e = reg instanceof JSONObject ? ((JSONObject) reg).optJSONArray("entities") : null;
                for (int i = 0; e != null && i < e.length(); i++) { JSONObject x = e.optJSONObject(i); if (x != null) woher.put(x.optString("ei"), x.optString("pl")); }
            } catch (Fehler ignored) { }                              // geht auch ohne
            JSONArray l = new JSONArray();
            for (int i = 0; alle instanceof JSONArray && i < ((JSONArray) alle).length(); i++) {
                JSONObject s = ((JSONArray) alle).optJSONObject(i), a = s == null ? null : s.optJSONObject("attributes");
                String id = s == null ? "" : s.optString("entity_id");
                if (a == null || !id.startsWith("sensor.") && !id.startsWith("number.") && !id.startsWith("input_number.")) continue;
                if (!EINHEIT.contains(a.optString("unit_of_measurement"))) continue;
                l.put(new JSONObject().put("id", id).put("s", s.optString("state")).put("u", a.optString("unit_of_measurement"))
                    .put("n", a.optString("friendly_name", id)).put("k", a.optString("device_class")).put("p", woher.containsKey(id) ? woher.get(id) : ""));
            }
            return new JSONObject().put("version", v[0]).put("prefs", prefs == null ? JSONObject.NULL : prefs).put("werte", l);
        } catch (JSONException e) { throw new Fehler("fremd", "unverstaendliche Antwort"); }
    }

    // ---------- laufende Werte ----------
    private final Object sperre = new Object();
    private Lauf lauf;

    private class Lauf extends Thread {
        final TreeSet<String> ids;
        final Map<String, String[]> werte = new HashMap<>();  // id -> Zustand, Einheit
        volatile long gefragt = System.nanoTime();
        volatile boolean bereit, zu;
        volatile IOException fehler;
        private volatile Ws ws;

        Lauf(TreeSet<String> ids) { this.ids = ids; setDaemon(true); setName("HomeAssistant"); }
        void ende() { zu = true; Ws w = ws; if (w != null) w.close(); }

        @Override public void run() {
            try (Ws w = verbinden(new String[1])) {
                ws = w;
                JSONArray l = new JSONArray();
                for (String s : ids) l.put(s);
                w.frist(10000);
                w.senden(new JSONObject().put("id", 1).put("type", "subscribe_entities").put("entity_ids", l));
                int nr = 1;
                boolean ping = false;
                while (!zu) {
                    String s;
                    try { s = w.empfangen().trim(); ping = false; }
                    catch (SocketTimeoutException e) {        // zehn Sekunden Ruhe: lebt die Verbindung noch?
                        if (ping || !bereit) throw new Fehler("netz", "Home Assistant schweigt");
                        w.senden(new JSONObject().put("id", ++nr).put("type", "ping"));
                        ping = true;
                        s = "";
                    }
                    if (System.nanoTime() - gefragt > 40000000000L) break;       // niemand fragt mehr (App im Hintergrund)
                    if (s.isEmpty()) continue;
                    JSONArray a = s.startsWith("[") ? new JSONArray(s) : new JSONArray().put(new JSONObject(s));
                    for (int i = 0; i < a.length(); i++) {
                        JSONObject j = a.getJSONObject(i);
                        if (j.optString("type").equals("result") && j.optInt("id") == 1 && !j.optBoolean("success")) throw new Fehler("fremd", "subscribe_entities abgelehnt");
                        if (j.optInt("id") == 1 && j.optString("type").equals("event")) nimm(j.optJSONObject("event"));
                    }
                }
            } catch (IOException e) { fehler = e; }
            catch (Exception e) { fehler = new Fehler("fremd", String.valueOf(e.getMessage())); }
            zu = true;
            synchronized (this) { notifyAll(); }
        }
        private synchronized void nimm(JSONObject e) {
            if (e == null) return;
            JSONObject a = e.optJSONObject("a"), c = e.optJSONObject("c");
            JSONArray r = e.optJSONArray("r");
            if (a != null) for (Iterator<String> it = a.keys(); it.hasNext(); ) {
                String id = it.next();
                JSONObject x = a.optJSONObject(id), at = x == null ? null : x.optJSONObject("a");
                if (x != null) werte.put(id, new String[] { x.optString("s"), at == null ? "" : at.optString("unit_of_measurement") });
            }
            if (c != null) for (Iterator<String> it = c.keys(); it.hasNext(); ) {
                String id = it.next();
                JSONObject x = c.optJSONObject(id), plus = x == null ? null : x.optJSONObject("+");
                String[] w = werte.get(id);
                if (plus == null || w == null) continue;
                JSONObject at = plus.optJSONObject("a");
                werte.put(id, new String[] { plus.has("s") ? plus.optString("s") : w[0], at != null && at.has("unit_of_measurement") ? at.optString("unit_of_measurement") : w[1] });
            }
            if (r != null) for (int i = 0; i < r.length(); i++) werte.remove(r.optString(i));
            bereit = true;
            notifyAll();
        }
        synchronized JSONObject stand(long ms) throws IOException {
            gefragt = System.nanoTime();
            long ende = System.nanoTime() + ms * 1000000;
            while (!bereit && !zu) {
                long rest = (ende - System.nanoTime()) / 1000000;
                if (rest <= 0) throw new Fehler("netz", "Home Assistant antwortet nicht");
                try { wait(rest); } catch (InterruptedException e) { throw new Fehler("abbruch", "abgebrochen"); }
            }
            if (zu) { if (fehler != null) throw fehler; throw new Fehler("netz", "Verbindung beendet"); }
            JSONObject w = new JSONObject();
            try {
                for (Map.Entry<String, String[]> x : werte.entrySet()) w.put(x.getKey(), new JSONObject().put("s", x.getValue()[0]).put("u", x.getValue()[1]));
                return new JSONObject().put("werte", w);
            } catch (JSONException e) { throw new Fehler("fremd", "Werte"); }
        }
    }

    JSONObject werte(List<String> ids, long ms) throws IOException {
        TreeSet<String> s = new TreeSet<>(ids);
        Lauf l;
        synchronized (sperre) {
            if (lauf == null || lauf.zu || !lauf.ids.equals(s)) {
                if (lauf != null) lauf.ende();
                lauf = new Lauf(s);
                lauf.start();
            }
            l = lauf;
        }
        return l.stand(ms);
    }

    void schliessen() { synchronized (sperre) { if (lauf != null) lauf.ende(); lauf = null; } }

    // ---------- Zuordnung ans eigene Display ----------
    private static final java.util.regex.Pattern FELD = java.util.regex.Pattern.compile("text\\..*pv_quelle_(solar|akku|ladestand|netz)(_\\d+)?");

    /**
     * Unsere Displays melden sich in Home Assistant mit vier Textfeldern „PV Quelle …“ (hass.h). Nur dort hinein schreibt die App, und nur,
     * wenn etwas anderes drinsteht. Ergebnis: Zahl der gefundenen Felder, vier je Display.
     */
    int display(JSONObject soll) throws IOException {
        for (Iterator<String> it = soll.keys(); it.hasNext(); ) if (soll.optString(it.next()).length() > 255) throw new Fehler("fremd", "Zuordnung zu lang");
        try (Ws w = verbinden(new String[1])) {
            w.frist(20000);
            Object alle = frage(w, 1, new JSONObject().put("type", "config/entity_registry/list_for_display"));
            JSONArray l = alle instanceof JSONObject ? ((JSONObject) alle).optJSONArray("entities") : null, ids = new JSONArray();
            Map<String, String> ziel = new HashMap<>();
            for (int i = 0; l != null && i < l.length(); i++) {
                JSONObject e = l.optJSONObject(i);
                java.util.regex.Matcher m = FELD.matcher(e == null ? "" : e.optString("ei"));
                if (!m.matches() || !"esphome".equals(e.optString("pl")) || !soll.has(m.group(1))) continue;
                ziel.put(m.group(), soll.optString(m.group(1)));
                ids.put(m.group());
            }
            if (ziel.isEmpty()) return 0;
            w.senden(new JSONObject().put("id", 2).put("type", "subscribe_entities").put("entity_ids", ids));
            JSONObject da = null;
            for (int i = 0; i < 50 && da == null; i++) {
                String s = w.empfangen().trim();
                JSONArray a = s.startsWith("[") ? new JSONArray(s) : new JSONArray().put(new JSONObject(s));
                for (int k = 0; k < a.length(); k++) {
                    JSONObject j = a.getJSONObject(k), ev = j.optJSONObject("event");
                    if (j.optInt("id") == 2 && ev != null) da = ev.optJSONObject("a") != null ? ev.optJSONObject("a") : new JSONObject();
                }
            }
            int id = 3, n = 0;
            for (Map.Entry<String, String> e : ziel.entrySet()) {
                JSONObject st = da == null ? null : da.optJSONObject(e.getKey());
                String ist = st == null ? "unavailable" : st.optString("s");
                if (ist.equals("unavailable")) continue;      // das Display ist gerade aus
                n++;
                if (ist.equals(e.getValue()) || e.getValue().isEmpty() && ist.equals("unknown")) continue;
                if (frage(w, id++, new JSONObject().put("type", "call_service").put("domain", "text").put("service", "set_value")
                    .put("target", new JSONObject().put("entity_id", e.getKey())).put("service_data", new JSONObject().put("value", e.getValue()))) == null) throw new Fehler("fremd", "Display nicht beschrieben");
            }
            return n;
        } catch (JSONException e) { throw new Fehler("fremd", "unverstaendliche Antwort"); }
    }
}
