package de.elektroautonews.balkonstrom;

import android.content.Context;
import android.net.ConnectivityManager;
import android.net.LinkAddress;
import android.net.LinkProperties;
import android.net.Network;
import android.net.NetworkCapabilities;
import android.net.nsd.NsdManager;
import android.net.nsd.NsdServiceInfo;
import android.net.wifi.WifiManager;
import com.getcapacitor.JSArray;
import com.getcapacitor.JSObject;
import com.getcapacitor.Plugin;
import com.getcapacitor.PluginCall;
import com.getcapacitor.PluginMethod;
import com.getcapacitor.annotation.CapacitorPlugin;
import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.HttpURLConnection;
import java.net.Inet4Address;
import java.net.InetAddress;
import java.net.InetSocketAddress;
import java.net.NetworkInterface;
import java.net.Socket;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.concurrent.LinkedBlockingQueue;
import java.util.concurrent.TimeUnit;
import org.json.JSONObject;

/**
 * Sucht Zendure-Geräte im WLAN:
 * 1. per mDNS (Dienst "_zendure._tcp", so meldet sich das Gerät laut zenSDK-Doku),
 * 2. danach IMMER alle Adressen im eigenen WLAN-Netz (/24, ohne Speicherfund bis /22) auf /properties/report abfragen.
 *
 * Der zweite Schritt lief frueher nur, wenn mDNS nichts fand. Dadurch blieb ein zweites
 * Zendure-Geraet (z. B. das Smart Meter 3CT) unsichtbar, sobald der Speicher sich per
 * mDNS gemeldet hatte. Jetzt werden beide Wege zusammengefuehrt.
 */
@CapacitorPlugin(name = "Discovery")
public class DiscoveryPlugin extends Plugin {

    private static final String SERVICE = "_zendure._tcp";

    /** Vollbild: Systemleisten weg und Bildschirm an, solange die App sichtbar ist (altes Tablet als Anzeige). */
    @PluginMethod
    public void vollbild(PluginCall call) {
        final boolean an = Boolean.TRUE.equals(call.getBoolean("an", false));
        getActivity().runOnUiThread(() -> {
            android.view.Window w = getActivity().getWindow();
            androidx.core.view.WindowInsetsControllerCompat c = androidx.core.view.WindowCompat.getInsetsController(w, w.getDecorView());
            if (an) {
                w.addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
                c.setSystemBarsBehavior(androidx.core.view.WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
                c.hide(androidx.core.view.WindowInsetsCompat.Type.systemBars());
            } else {
                w.clearFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
                c.show(androidx.core.view.WindowInsetsCompat.Type.systemBars());
            }
            call.resolve();
        });
    }

    /**
     * WLAN des Handys fuer die Kopfzeile: ob es im WLAN haengt und mit welchem
     * Pegel. Nur die Signalstaerke, nicht der Netzname - dafuer braucht Android
     * keine Standortfreigabe, ACCESS_WIFI_STATE genuegt.
     */
    @PluginMethod
    public void wlan(PluginCall call) {
        JSObject r = new JSObject();
        boolean wlan = false; int rssi = 0;
        try {
            ConnectivityManager cm = (ConnectivityManager) getContext().getSystemService(Context.CONNECTIVITY_SERVICE);
            Network n = cm.getActiveNetwork();
            NetworkCapabilities nc = n == null ? null : cm.getNetworkCapabilities(n);
            wlan = nc != null && nc.hasTransport(NetworkCapabilities.TRANSPORT_WIFI);
            if (wlan) {
                if (android.os.Build.VERSION.SDK_INT >= 29) rssi = nc.getSignalStrength();
                if (rssi == 0 || rssi == Integer.MIN_VALUE) {
                    WifiManager wm = (WifiManager) getContext().getApplicationContext().getSystemService(Context.WIFI_SERVICE);
                    rssi = wm.getConnectionInfo().getRssi();
                }
            }
        } catch (Exception ignored) { }
        r.put("wlan", wlan);
        r.put("rssi", rssi);
        call.resolve(r);
    }

    @PluginMethod
    public void search(PluginCall call) {
        final int mdnsMs = call.getInt("mdnsMs", 4000);
        final int passes = Math.max(1, Math.min(3, call.getInt("passes", 1)));
        new Thread(() -> {
            try {
                int[] net = ownIpv4();
                // Nur falls im WLAN kein Speicher antwortet: VPN nach Hause (WireGuard) und Umgebung schon bekannter Geraete
                List<Integer> weitere = zusatzNetze(call.getArray("nahe", new JSArray()), net);
                boolean nurVpn = net == null && !weitere.isEmpty();
                if (nurVpn) net = new int[]{ weitere.remove(0), 24 };       // mobil unterwegs, nur per VPN verbunden
                if (net == null) { call.reject("Das Handy ist nicht mit einem WLAN verbunden."); return; }
                Map<String, JSObject> found = new LinkedHashMap<>();
                PORT502.clear();
                Thread ruf = new Thread(() -> venusHorchen(3000)); ruf.start();   // Marstek ruft sich jede Sekunde selbst aus
                try { mdns(mdnsMs, found); } catch (Exception ignored) { }
                ruf.join(3500);
                int perMdns = found.size();
                // Immer absuchen, damit stille Geraete nicht fehlen. Mehrere Durchlaeufe,
                // weil ein beschaeftigtes Geraet eine einzelne Anfrage verschlucken kann.
                // Fehlt nach dem ersten Durchlauf noch ein Speicher, wartet der zweite laenger (Epicuros, 22.12.: 800 Pro nicht gefunden).
                int netz = net[0] & (-1 << 8);
                for (int i = 0; i < passes; i++) scan(net[0], netz + 1, netz + 254, i > 0 && !speicherDa(found) ? 1800 : 700, 48, found);
                // Vergibt der Router mehr als 254 Adressen, liegt der Speicher vielleicht im Nachbarbereich
                // (Handy 192.168.0.x, Speicher 192.168.1.x): bis zu 1022 Adressen, nur wenn noch keiner gefunden ist.
                boolean breit = net[1] < 24 && !speicherDa(found);
                if (breit) {
                    int kurz = Math.max(net[1], 22), von = net[0] & (-1 << (32 - kurz)), bis = von + (1 << (32 - kurz)) - 1;
                    scan(net[0], von + 1, netz - 1, 1000, 96, found);
                    scan(net[0], netz + 255, bis - 1, 1000, 96, found);
                }
                JSArray auch = new JSArray();
                for (int w : weitere) {
                    if (speicherDa(found)) break;
                    auch.put(ipStr(w) + "/24");
                    scan(net[0], w + 1, w + 254, 1500, 64, found);
                }
                foxNachfragen(found, new ArrayList<>(PORT502.keySet()));
                String via = perMdns > 0 ? (found.size() > perMdns ? "mdns+scan" : "mdns") : "scan";
                JSArray arr = new JSArray();
                for (JSObject o : found.values()) arr.put(o);
                JSObject ret = new JSObject();
                ret.put("devices", arr);
                ret.put("via", via);
                JSObject stumm = new JSObject();             // Port 502 offen, aber nichts davon erkannt
                for (Map.Entry<String, String> e : PORT502.entrySet()) if (!found.containsKey(e.getKey())) stumm.put(e.getKey(), e.getValue());
                ret.put("port502", stumm);
                ret.put("ownIp", ipStr(net[0]));
                // Fuer den Netzbericht: welches Netz wurde abgesucht und wie breit.
                int prefix = breit ? Math.max(net[1], 22) : Math.max(net[1], 24);
                ret.put("weitere", auch);
                ret.put("nurVpn", nurVpn);
                ret.put("prefix", prefix);
                ret.put("netz", ipStr(net[0] & (-1 << (32 - prefix))));
                ret.put("geprueft", prefix >= 31 ? 0 : (1 << (32 - prefix)) - 2);
                // Getrennt gehalten: ein Dongle, der nur per UDP antwortet, soll nicht
                // versehentlich als Speicher ausgewaehlt werden koennen.
                JSArray ua = new JSArray();
                for (JSObject o : wifikit(net, call.getInt("udpMs", 1500))) ua.put(o);
                ret.put("udp", ua);
                call.resolve(ret);
            } catch (Exception e) {
                call.reject(e.getMessage() != null ? e.getMessage() : e.toString());
            }
        }).start();
    }

    /**
     * Zum Schluss, in Ruhe: Wer Port 502 offen hat und unerkannt blieb, ist vielleicht ein Fox, den die Fragen fuer andere Hersteller
     * beschaeftigt haben (Michael, 1.1.2027). Erst jetzt, damit Huaweis Dongle und Marstek keine fremde Frage zusaetzlich bekommen.
     */
    private void foxNachfragen(Map<String, JSObject> found, java.util.Collection<String> ips) throws InterruptedException {
        List<String> offen = new ArrayList<>();
        for (String ip : ips) if (!found.containsKey(ip) && !foxKlar(ip) && offen.size() < 4) offen.add(ip);
        for (int v = 0; v < 3 && !offen.isEmpty(); v++) {
            Thread.sleep(FOX_RUHE);
            for (java.util.Iterator<String> i = offen.iterator(); i.hasNext(); ) {
                String ip = i.next();
                JSObject f = foxWrLesen(ip, true);
                if (f == null) { if (foxKlar(ip)) i.remove(); continue; }
                i.remove();
                if (foxWrGeht(f)) melde(found, ip, foxWrFund(ip, f));
                else PORT502.put(ip, "Fox mit Akku, als Solarquelle nicht geeignet " + f);
            }
        }
    }
    private static final int FOX_RUHE = 8000;
    /** Hat das Geraet schon eindeutig geantwortet (anderer Hersteller oder Fox mit Akku), kostet noch einmal fragen nur Zeit. */
    private static boolean foxKlar(String ip) {
        String g = PORT502.get(ip);
        return g != null && (g.startsWith("Fox mit Akku") || g.startsWith("antwortet, Name") && !g.contains("stumm") && !g.contains("nicht lesbar"));
    }

    // Jeden neuen Fund sofort an die App melden (Ereignis "fund"), damit die Liste
    // schon waehrend der Suche waechst (Eugen 7.12.).
    private void melde(Map<String, JSObject> found, String ip, JSObject o) {
        JSObject alt = found.get(ip);
        boolean neu = alt == null;
        // Der Suchlauf fragt jedes Geraet erneut; ein per mDNS gelerntes Modell bleibt erhalten
        if (!neu && o.optString("product", "").isEmpty()) o.put("product", alt.optString("product", ""));
        found.put(ip, o);
        if (neu) { try { notifyListeners("fund", o); } catch (Exception ignored) { } }
    }

    // ---------- mDNS ----------
    private void mdns(int ms, Map<String, JSObject> found) throws InterruptedException {
        Context ctx = getContext();
        WifiManager wm = (WifiManager) ctx.getApplicationContext().getSystemService(Context.WIFI_SERVICE);
        WifiManager.MulticastLock lock = null;
        if (wm != null) { lock = wm.createMulticastLock("balkonstrom"); lock.setReferenceCounted(false); lock.acquire(); }
        NsdManager nsd = (NsdManager) ctx.getSystemService(Context.NSD_SERVICE);
        final LinkedBlockingQueue<NsdServiceInfo> queue = new LinkedBlockingQueue<>();
        NsdManager.DiscoveryListener dl = new NsdManager.DiscoveryListener() {
            @Override public void onDiscoveryStarted(String t) { }
            @Override public void onDiscoveryStopped(String t) { }
            @Override public void onStartDiscoveryFailed(String t, int c) { }
            @Override public void onStopDiscoveryFailed(String t, int c) { }
            @Override public void onServiceFound(NsdServiceInfo s) { queue.offer(s); }
            @Override public void onServiceLost(NsdServiceInfo s) { }
        };
        try {
            nsd.discoverServices(SERVICE, NsdManager.PROTOCOL_DNS_SD, dl);
            long end = System.currentTimeMillis() + ms;
            while (true) {
                long left = end - System.currentTimeMillis();
                if (left <= 0) break;
                NsdServiceInfo s = queue.poll(left, TimeUnit.MILLISECONDS);
                if (s == null) break;
                NsdServiceInfo r = resolve(nsd, s, 3000);
                if (r == null || r.getHost() == null) continue;
                InetAddress host = r.getHost();
                if (!(host instanceof Inet4Address)) continue;
                String ip = host.getHostAddress();
                JSObject o = probe(ip, 2500);
                // Das Smart Meter nennt sein Modell nicht im Bericht, wohl aber im Dienstnamen: Zendure-SmartMeter3CT-...
                // Dasselbe, wenn der Speicher sich meldet, aber nicht rechtzeitig antwortet (schwaches WLAN, Epicuros 22.12.):
                // frueher fehlte dann das Modell, und die App zeigte ihn nicht als Speicher an.
                if (o == null) { o = new JSObject(); o.put("ip", ip); }
                if (o.optString("product", "").isEmpty() && !o.has("art")) {
                    java.util.regex.Matcher m = java.util.regex.Pattern.compile("^Zendure-(.+)-[^-]+$").matcher(s.getServiceName());
                    if (m.matches()) o.put("product", m.group(1));
                }
                o.put("name", s.getServiceName());
                o.put("port", r.getPort());
                melde(found, ip, o);
                // Nach dem ersten Treffer nur noch kurz auf weitere Geräte warten
                end = Math.min(end, System.currentTimeMillis() + 1500);
            }
        } finally {
            try { nsd.stopServiceDiscovery(dl); } catch (Exception ignored) { }
            if (lock != null) lock.release();
        }
    }

    private NsdServiceInfo resolve(NsdManager nsd, NsdServiceInfo s, int ms) throws InterruptedException {
        final CountDownLatch latch = new CountDownLatch(1);
        final NsdServiceInfo[] out = new NsdServiceInfo[1];
        try {
            nsd.resolveService(s, new NsdManager.ResolveListener() {
                @Override public void onResolveFailed(NsdServiceInfo i, int c) { latch.countDown(); }
                @Override public void onServiceResolved(NsdServiceInfo i) { out[0] = i; latch.countDown(); }
            });
        } catch (Exception e) { return null; }
        latch.await(ms, TimeUnit.MILLISECONDS);
        return out[0];
    }

    // ---------- Netz absuchen ----------
    private static boolean speicherDa(Map<String, JSObject> found) {
        for (JSObject o : found.values()) if (o.optString("product", "").toLowerCase(java.util.Locale.ROOT).matches("(solarflow|anker|solakon|foxess|marstek|ecoflow|indevolt|sunenergyxt|speicher \\(aecc).*")) return true;
        return false;
    }
    /** von..bis: Adressen einschliesslich; bei grossen Netzen nacheinander in mehreren Teilen aufgerufen. */
    private void scan(int eigene, int von, int bis, int verbindenMs, int gleichzeitig, Map<String, JSObject> found) throws InterruptedException {
        if (von > bis) return;
        ExecutorService ex = Executors.newFixedThreadPool(gleichzeitig);
        List<Future<JSObject>> fs = new ArrayList<>();
        for (int a = von; a <= bis; a++) {
            if (a == eigene) continue;
            final String ip = ipStr(a);
            fs.add(ex.submit(() -> probe(ip, verbindenMs)));
        }
        ex.shutdown();
        for (Future<JSObject> f : fs) {
            try { JSObject o = f.get(); if (o != null) melde(found, o.getString("ip"), o); } catch (Exception ignored) { }
        }
    }

    /** Fragt http://ip/properties/report ab – antwortet dort ein Zendure-Gerät, kommen IP, Seriennummer und Modell zurück. */
    private JSObject probe(String ip, int verbindenMs) {
        HttpURLConnection c = null;
        boolean web = false;                             // dort antwortet ueberhaupt ein Webserver
        try {
            c = (HttpURLConnection) new URL("http://" + ip + "/properties/report").openConnection();
            c.setConnectTimeout(verbindenMs);
            c.setReadTimeout(verbindenMs > 700 ? 5000 : 2500);
            int code = c.getResponseCode();
            web = code > 0;
            if (code != 200) throw new Exception("kein 200");
            JSONObject j = new JSONObject(read(c.getInputStream()));
            // Das Smart Meter 3CT antwortet auf denselben Pfad, liefert aber eine ganz
            // andere Struktur: total_power und die drei Phasen, ohne properties, sn oder
            // product. Die alte Pruefung hat es deshalb weggeworfen. Auf /properties/report
            // antwortet ohnehin nichts anderes als ein Zendure-Geraet, also reicht gueltiges JSON.
            if (j.length() == 0) throw new Exception("leeres JSON");
            JSObject o = new JSObject();
            o.put("ip", ip);
            o.put("sn", j.optString("sn", ""));
            o.put("product", j.optString("product", ""));
            // Hinweis fuer die App, falls das Geraet sich nicht selbst benennt
            o.put("meter", j.has("total_power") || j.has("totalPower"));
            return o;
        } catch (Exception e) {
            // Kein Zendure-Geraet. Zuerst die anderen Smart Meter - ein Shelly kann
            // zusaetzlich Modbus sprechen und darf nicht als Fremdgeraet enden.
            boolean niemand = !web && e instanceof java.net.SocketTimeoutException && String.valueOf(e.getMessage()).contains("connect");   // dort ist gar kein Geraet
            String art = web ? zaehlerArt(ip) : null;
            if (art != null) {
                JSObject o = new JSObject();
                o.put("ip", ip);
                o.put("sn", "");
                o.put("product", "");
                o.put("meter", true);
                o.put("art", art);
                if (art.startsWith("shelly")) {              // Modellkennung und eigener Name aus der Shelly-App
                    JSONObject s = json(ip, "/shelly");
                    if (s != null) {
                        o.put("modell", s.optString("model", s.optString("type", "")));
                        o.put("eigen", shellyName(s, ip, "/rpc/EM.GetConfig?id=0"));
                    }
                }
                if (art.equals("ecotracker")) {              // der IOmeter liefert dasselbe Format, nur er kennt /v1/status
                    JSONObject s = json(ip, "/v1/status");
                    if (s != null && s.optString("__typename", "").startsWith("iometer")) o.put("modell", "IOmeter");
                }
                return o;
            }
            JSObject sh = web ? shellyMessung(ip) : null;    // messender Shelly: daran kann eine Solaranlage haengen
            if (sh != null) return sh;
            JSObject zu = web ? shellyGesperrt(ip) : null;   // Shelly mit Passwort: nur melden (Mave242, Forum 30.12.)
            if (zu != null) return zu;
            JSObject dtu = web ? dtuMessung(ip) : null;      // OpenDTU: Summe aller Hoymiles-Wechselrichter
            if (dtu != null) return dtu;
            JSObject ahoy = web ? ahoyMessung(ip) : null;    // AhoyDTU: dasselbe, je Wechselrichter
            if (ahoy != null) return ahoy;
            JSObject fro = web ? froniusMessung(ip) : null;  // Fronius ohne Smart Meter und ohne Akku
            if (fro != null) return fro;
            // Speicher mit eigener Schnittstelle (Fremd.java, Eugen 2.1.2027)
            Fremd.Fund fs = web ? Fremd.sun(ip, 1500, 2500) : null;
            if (fs == null && !niemand) fs = Fremd.aecc(ip, Math.min(verbindenMs, 1500), 2500);
            if (fs == null && !niemand) fs = Fremd.indevolt(ip, Math.min(verbindenMs, 1500), 2500, true);
            if (fs != null) return speicher(ip, fs.name);
            // Vielleicht spricht dort aber Modbus TCP – so meldet
            // sich z. B. ein GoodWe-Speicher am LAN-Dongle. Port 502 ist eindeutig
            // genug, im Heimnetz lauscht dort sonst praktisch nichts.
            // Marstek nimmt nur eine Verbindung an: wer am Rundruf erkannt ist, wird hier gar nicht erst gefragt (Eugen, 31.12.)
            String venus = venusGehoert(ip, web);
            if (venus != null) {
                JSObject o = new JSObject();
                o.put("ip", ip); o.put("sn", ""); o.put("product", venus); o.put("meter", false);
                return o;
            }
            // Zuerst Anker: Die Solarbank weist kurz nach einer Verbindung die naechste vielleicht ab.
            JSObject anker = ankerLesen(ip, Math.min(verbindenMs, 800), 1500);
            if (anker != null && ankerDa(anker)) {
                JSObject o = new JSObject();
                o.put("ip", ip);
                o.put("sn", "");
                o.put("product", anker.has("name") ? anker.optString("name") : "Anker Solarbank");
                o.put("meter", false);
                return o;
            }
            if (!offen(ip, 502, Math.min(verbindenMs, 800))) return null;    // Port zu: die folgenden Fragen mit ihren Pausen sparen
            JSObject ven = venusLesen(ip, Math.min(verbindenMs, 800), 1500, true);
            if (ven != null) {
                JSObject o = new JSObject();
                o.put("ip", ip); o.put("sn", ""); o.put("product", ven.optString("name")); o.put("meter", false);
                return o;
            }
            JSObject fox = foxLesen(ip, Math.min(verbindenMs, 800), 1500, true);   // Solakon ONE und baugleiche (Eugen, 31.12.)
            if (fox != null) {
                JSObject o = new JSObject();
                o.put("ip", ip);
                o.put("sn", "");
                o.put("product", fox.optString("name"));
                o.put("meter", false);
                return o;
            }
            fs = Fremd.eco(ip, Math.min(verbindenMs, 800), 1500, true);
            if (fs != null) return speicher(ip, fs.name);
            JSObject hua = null;
            int unit = modbusUnit(ip);
            if (unit < 0) {                                  // Huaweis SDongle antwortet erst eine Weile nach dem Verbinden
                hua = offen(ip, 502, 500) ? huaweiLesen(ip, true) : null;
                if (hua == null) {                           // schweigt auf alles Unbekannte: so auch der Fox (Michael, 1.1.2027)
                    JSObject f = offen(ip, 502, 500) ? foxWrLesen(ip, true) : null;
                    if (f != null && !foxWrGeht(f)) PORT502.put(ip, "Fox mit Akku, als Solarquelle nicht geeignet " + f);
                    return foxWrGeht(f) ? foxWrFund(ip, f) : null;
                }
                unit = hua.optInt("unit", 1);
            }
            // FoxESS H3 Smart und H3-Pro ohne Akku als Solarquelle (HLP2, 1.1.2027). Unter 247 gleich fragen, sonst erst nach allen anderen
            JSObject fwr = unit == 247 ? foxWrLesen(ip, true) : null;
            if (foxWrGeht(fwr)) return foxWrFund(ip, fwr);
            JSObject az = hua != null ? null : ankerZaehlerLesen(ip, 1200, 2500, true);   // Anker Smart Meter Gen 2 und P1 Meter (Eugen, 1.1.2027)
            if (az != null) {
                JSObject o = new JSObject();
                o.put("ip", ip); o.put("sn", ""); o.put("product", ""); o.put("meter", true);
                o.put("art", "ankerzaehler"); o.put("modell", az.optString("modell"));
                return o;
            }
            JSObject stecker = hua != null ? null : plugLesen(ip, unit, 1200, 2500);   // Anker Smart Plug: kann eine Solaranlage messen, wie ein Shelly
            JSObject o = new JSObject();
            o.put("ip", ip);
            o.put("sn", "");
            o.put("product", "");
            o.put("meter", false);
            if (stecker != null && stecker.has("r") && "QNA".equals(stecker.optString("code"))) {
                o.put("art", "shellypv");
                o.put("modell", "Anker Smart Plug");
                o.put("unit", unit);
                o.put("roh", stecker.toString());
                return o;
            }
            JSObject sma = hua != null ? null : smaLesen(ip);            // SMA-Wechselrichter ohne Akku als Solarquelle (Manfred, 30.12.)
            if (sma != null && sma.optLong("r30051") == 8001 && sma.has("r30775")) {
                o.put("art", "shellypv"); o.put("modell", "SMA Modbus"); o.put("unit", unit); o.put("roh", sma.toString());
                return o;
            }
            // Huawei ohne Akku als Solarquelle (DerRenz, 31.12.); mit Akku mischte der Ausgang Solar- und Akkustrom
            if (hua == null) hua = huaweiLesen(ip, true);
            if (hua != null && hua.has("r32080") && hua.optLong("r37000", -1) == 0) {
                o.put("art", "shellypv"); o.put("modell", "Huawei Modbus"); o.put("unit", hua.optInt("unit", 1)); o.put("roh", hua.toString());
                return o;
            }
            if (hua == null && fwr == null && foxWrGeht(fwr = foxWrLesen(ip, true))) return foxWrFund(ip, fwr);
            o.put("modbus", true);
            o.put("unit", unit);
            return o;
        } finally {
            if (c != null) c.disconnect();
        }
    }

    private static JSObject speicher(String ip, String name) { JSObject o = new JSObject(); o.put("ip", ip); o.put("sn", ""); o.put("product", name); o.put("meter", false); return o; }

    /** EcoFlow, AECC, Indevolt und SunEnergyXT fuer die laufende Anzeige; art: eco, aecc, ind, sun. Antwort: name und r (Register) oder t (Text). */
    @PluginMethod
    public void fremd(PluginCall call) {
        final String ip = call.getString("ip", ""), art = call.getString("art", "");
        new Thread(() -> {
            Fremd.Fund f = ip.isEmpty() ? null : art.equals("eco") ? Fremd.eco(ip, 2500, 2500, false) : art.equals("aecc") ? Fremd.aecc(ip, 2500, 4000)
                : art.equals("ind") ? Fremd.indevolt(ip, 2500, 4000, false) : art.equals("sun") ? Fremd.sun(ip, 2500, 4000) : null;
            if (f == null) { call.reject("antwortet nicht oder anderes Geraet"); return; }
            JSObject o = new JSObject(), r = new JSObject(); o.put("name", f.name); o.put("t", f.text);
            for (Map.Entry<Integer, int[]> x : f.r.entrySet()) r.put("" + x.getKey(), liste(x.getValue()));
            o.put("r", r); call.resolve(o);
        }).start();
    }

    // ---------- Smart Meter anderer Hersteller ----------

    /** Shelly Pro 3EM / 3EM Gen3, EcoTracker, Shelly 3EM (1. Generation) - dieselben Pfade wie ZAEHLER_ARTEN in index.html. */
    private String zaehlerArt(String ip) {
        JSONObject j = json(ip, "/rpc/EM.GetStatus?id=0");
        if (j != null && j.has("total_act_power")) return "shelly";
        j = json(ip, "/v1/json");
        if (j != null && j.has("power") && (j.has("energyCounterIn") || j.has("powerAvg"))) return "ecotracker";
        j = json(ip, "/status");
        if (j != null && j.has("total_power") && j.has("emeters")) return "shelly3em";
        // Weitere (21.12., wie leseZaehler() in daten.h, ungetestet)
        j = json(ip, "/api/v1/data");
        if (j != null && j.has("smr_version") && j.has("active_power_w")) return "homewizard";
        j = json(ip, "/rpc/EM1.GetStatus?id=0");
        if (j != null && j.has("act_power")) return "shellyem1";
        j = json(ip, "/cm?cmnd=Status%2010");
        if (j != null && j.toString().matches("(?s).*\\\"Power_curr?\\\"\\s*:\\s*-?[0-9].*")) return "tasmota";
        j = json(ip, "/solar_api/v1/GetPowerFlowRealtimeData.fcgi");
        if (j != null) { JSONObject b = j.optJSONObject("Body"), d = b == null ? null : b.optJSONObject("Data"), s = d == null ? null : d.optJSONObject("Site");
            if (s != null && !s.isNull("P_Grid")) return "fronius"; }
        return null;
    }

    /** Shelly 1PM, Plug S, PM Mini ... - kein Smart Meter, der Nutzer waehlt ihn als Solarquelle. Wie leseShelly() in daten.h. */
    private JSObject shellyMessung(String ip) {
        JSONObject s = json(ip, "/shelly");
        if (s == null || !s.has("mac")) return null;
        String kanal = "/rpc/Switch.GetConfig?id=0";
        JSONObject j = json(ip, "/rpc/Switch.GetStatus?id=0");
        if (j == null || !j.has("apower")) { j = json(ip, "/rpc/PM1.GetStatus?id=0"); kanal = "/rpc/PM1.GetConfig?id=0"; }
        if (j == null || !j.has("apower")) { j = json(ip, "/meter/0"); if (j == null || !j.has("is_valid")) return null; kanal = "/settings/relay/0"; }
        JSObject o = new JSObject();
        o.put("ip", ip);
        o.put("sn", "");
        o.put("product", "");
        o.put("meter", false);
        o.put("art", "shellypv");
        o.put("modell", s.optString("model", s.optString("type", "")));
        o.put("eigen", shellyName(s, ip, kanal));
        o.put("roh", j.toString());
        return o;
    }

    /** Eigener Name: der des Geraets, sonst der des Kanals. Den Namen aus der Shelly-App gibt er lokal oft nicht heraus (berniewet, 30.12.), dafür nameSetzen() in index.html. */
    private String shellyName(JSONObject shelly, String ip, String kanal) {
        String n = shelly.isNull("name") ? "" : shelly.optString("name", "").trim();
        if (n.isEmpty()) { JSONObject k = json(ip, kanal); if (k != null && !k.isNull("name")) n = k.optString("name", "").trim(); }
        return n;
    }

    /** Shelly mit Passwort: Modell und Name nennt er auf /shelly trotzdem, Messwerte nicht (Gen2+ auth_en, 1. Generation auth). */
    private JSObject shellyGesperrt(String ip) {
        JSONObject s = json(ip, "/shelly");
        if (s == null || !s.has("mac") || !(s.optBoolean("auth_en", false) || s.optBoolean("auth", false))) return null;
        JSObject o = new JSObject();
        o.put("ip", ip);
        o.put("sn", "");
        o.put("product", "");
        o.put("meter", false);
        o.put("art", "shellysperre");
        o.put("modell", s.optString("model", s.optString("type", "")));
        if (!s.isNull("name")) o.put("eigen", s.optString("name", ""));
        return o;
    }

    /** OpenDTU, nur die Summen. Seriennummern und Namen der Wechselrichter bleiben hier. */
    private JSObject dtuMessung(String ip) {
        try {
            JSONObject j = json(ip, "/api/livedata/status");
            if (j == null || !j.has("inverters") || !j.getJSONObject("total").getJSONObject("Power").has("v")) return null;
            JSONObject r = new JSONObject();
            r.put("inverters", new org.json.JSONArray());
            r.put("anzahl", j.getJSONArray("inverters").length());
            r.put("total", j.getJSONObject("total"));
            JSObject o = new JSObject();
            o.put("ip", ip);
            o.put("sn", "");
            o.put("product", "");
            o.put("meter", false);
            o.put("art", "shellypv");
            o.put("modell", "OpenDTU");
            o.put("roh", r.toString());
            return o;
        } catch (Exception e) {
            return null;
        }
    }

    /** AhoyDTU 0.8.x, nur Leistung und Zustand je Wechselrichter. Namen bleiben hier. */
    private JSObject ahoyMessung(String ip) {
        try {
            JSONObject j = json(ip, "/api/index");
            org.json.JSONArray a = j == null ? null : j.getJSONArray("inverter"), n = new org.json.JSONArray();
            if (a == null || a.length() == 0) return null;
            for (int i = 0; i < a.length(); i++) {
                JSONObject v = a.getJSONObject(i), w = new JSONObject();
                w.put("cur_pwr", v.getDouble("cur_pwr"));
                w.put("is_avail", v.getBoolean("is_avail"));
                n.put(w);
            }
            JSONObject r = new JSONObject();
            r.put("inverter", n);
            JSONObject g = j.optJSONObject("generic");
            if (g != null) r.put("version", g.optString("version", ""));
            JSObject o = new JSObject();
            o.put("ip", ip);
            o.put("sn", "");
            o.put("product", "");
            o.put("meter", false);
            o.put("art", "shellypv");
            o.put("modell", "AhoyDTU");
            o.put("roh", r.toString());
            return o;
        } catch (Exception e) {
            return null;
        }
    }

    /** Fronius-Wechselrichter als Solarquelle: nur der Block Site. Mit Smart Meter ist er schon als Zaehler erkannt. */
    private JSObject froniusMessung(String ip) {
        try {
            JSONObject j = json(ip, "/solar_api/v1/GetPowerFlowRealtimeData.fcgi", 5000);
            JSONObject s = j == null ? null : j.getJSONObject("Body").getJSONObject("Data").getJSONObject("Site");
            if (s == null || !s.has("P_PV") || !s.isNull("P_Akku")) return null;
            JSObject o = new JSObject();
            o.put("ip", ip);
            o.put("sn", "");
            o.put("product", "");
            o.put("meter", false);
            o.put("art", "shellypv");
            o.put("modell", "Fronius");
            o.put("roh", new JSONObject().put("Site", s).toString());
            return o;
        } catch (Exception e) {
            return null;
        }
    }

    private JSONObject json(String ip, String pfad) { return json(ip, pfad, 2500); }

    private JSONObject json(String ip, String pfad, int leseMs) {
        HttpURLConnection c = null;
        try {
            c = (HttpURLConnection) new URL("http://" + ip + pfad).openConnection();
            c.setConnectTimeout(1500);                    // EcoTracker fehlte am 19.12. einmal in der Suche
            c.setReadTimeout(leseMs);
            return c.getResponseCode() == 200 ? new JSONObject(read(c.getInputStream())) : null;
        } catch (Exception e) {
            return null;
        } finally {
            if (c != null) c.disconnect();
        }
    }

    // ---------- Modbus TCP ----------

    /** Probiert die ueblichen Geraeteadressen durch. Rueckgabe: die erste, die antwortet, sonst -1. */
    private int modbusUnit(String ip) {
        for (int unit : new int[] { 1, 247 }) {
            int[] r = modbusRead(ip, unit, 35100, 1, 350, 1200);
            if (r != null) return unit;                 // Antwort kam an, auch eine Fehlerantwort zaehlt
        }
        return -1;
    }

    /**
     * Liest Halteregister (Funktionscode 3). Rueckgabe: die Werte, bei einer
     * Modbus-Fehlerantwort ein leeres Feld, bei gar keiner Antwort null.
     */
    private int[] modbusRead(String ip, int unit, int start, int count, int connectMs, int readMs) {
        Socket so = null;
        try {
            so = new Socket();
            so.connect(new InetSocketAddress(ip, 502), connectMs);
            so.setSoTimeout(readMs);
            byte[] req = new byte[] {
                0x00, 0x01,                                   // Vorgangsnummer
                0x00, 0x00,                                   // Protokoll 0 = Modbus
                0x00, 0x06,                                   // Laenge der folgenden Bytes
                (byte) unit, 0x03,                            // Geraeteadresse, Funktionscode 3
                (byte) (start >> 8), (byte) start,
                (byte) (count >> 8), (byte) count
            };
            OutputStream out = so.getOutputStream();
            out.write(req); out.flush();
            DataInputStream in = new DataInputStream(so.getInputStream());
            byte[] head = new byte[8];
            in.readFully(head);
            if (head[2] != 0 || head[3] != 0) return null;    // kein Modbus
            int fc = head[7] & 0xFF;
            if (fc == 0x83) { in.read(); return new int[0]; } // Fehlerantwort – Geraet spricht Modbus
            if (fc != 0x03) return null;
            int bytes = in.read();
            if (bytes < 0 || bytes > 250) return null;
            byte[] data = new byte[bytes];
            in.readFully(data);
            int[] regs = new int[bytes / 2];
            for (int i = 0; i < regs.length; i++)
                regs[i] = ((data[2 * i] & 0xFF) << 8) | (data[2 * i + 1] & 0xFF);
            return regs;
        } catch (Exception e) {
            return null;
        } finally {
            try { if (so != null) so.close(); } catch (Exception ignored) { }
        }
    }

    // ---------- Anker Solarbank 4 Pro / Max (Modbus TCP, Eugen 25.12.2026) ----------
    // Nur lesen: Eingangsregister (Funktion 4), dieselben Bloecke wie holeAnker() in pvmonitor.ino. Alles ueber eine
    // Verbindung. Ausgewertet wird in index.html (ankerBericht).

    /** Bloecke a (ab 10000), b (ab 10208) und Modellname m (ab 32768) roh. null: Port 502 zu oder gar keine Antwort. */
    private JSObject ankerLesen(String ip, int connectMs, int readMs) {
        try (Socket so = new Socket()) {
            so.connect(new InetSocketAddress(ip, 502), connectMs);
            PORT502.putIfAbsent(ip, "nicht erkannt");         // die erste Frage an Port 502; gilt nur, solange nichts anderes gefunden wird
            so.setSoTimeout(readMs);
            OutputStream out = so.getOutputStream();
            DataInputStream in = new DataInputStream(so.getInputStream());
            JSObject o = new JSObject();
            int[] a = new int[0];
            int unit = 1;
            for (int u : new int[] { 1, 2, 247 }) {
                unit = u;
                a = frage4(out, in, u, 10000, 20);
                if (a.length == 20) break;                    // Fehlerantwort: naechste Geraeteadresse
            }
            o.put("unit", unit);
            if (a.length != 20) return o;
            o.put("a", liste(a));
            try {
                int[] b = frage4(out, in, unit, 10208, 44);
                if (b.length == 44) o.put("b", liste(b));
                int[] m = frage4(out, in, unit, 32768, 5);
                if (m.length == 5) o.put("m", liste(m));
                int[] sn = frage4(out, in, unit, 10100, 12);
                String code = ankerCode(sn);                  // nur der Modellcode, die Seriennummer selbst bleibt hier
                if (!code.isEmpty()) { o.put("code", code); o.put("name", ankerName(code)); }
                ankerGrenzen(out, in, ip, unit, o);
            } catch (Exception ignored) { }                   // Block a genuegt
            return o;
        } catch (Exception e) {
            return null;
        }
    }

    // Ladegrenzen (32775 = welche es gibt, Halteregister 60000 bis 60003, nur lesen): hoechstens einmal je Minute, dazwischen die
    // gemerkten Werte. Antwortet das Geraet darauf gar nicht, erst nach zehn Minuten wieder. Wie holeAnker() in pvmonitor.ino.
    private static final java.util.Map<String, Object[]> GRENZEN = new java.util.concurrent.ConcurrentHashMap<>();
    private void ankerGrenzen(OutputStream out, DataInputStream in, String ip, int unit, JSObject o) {
        long jetzt = android.os.SystemClock.elapsedRealtime();
        Object[] alt = GRENZEN.get(ip);
        int[] k = alt == null ? null : (int[]) alt[1], g = alt == null ? null : (int[]) alt[2];
        if (alt == null || jetzt >= (Long) alt[0]) {
            long pause = 600000;
            try {
                int[] kn = frage4(out, in, unit, 32775, 1), gn = frage(out, in, unit, 3, 60000, 4);
                k = kn; if (gn.length == 4) { g = gn; pause = 60000; }
            } catch (Exception ignored) { }
            GRENZEN.put(ip, new Object[] { jetzt + pause, k, g });
        }
        if (k != null && k.length == 1) o.put("k", k[0]);
        if (g != null) o.put("g", liste(g));
    }

    /**
     * Anker Smart Plug Gen 2 (Matthias, 27.12.2026), nur fuer den Bericht: Register 30029 bis 30037 (Schaltzustand, Leistung /10 W,
     * Spannung /10 V, Strom /100 A, Energie /1000 kWh, ..., Temperatur /10). null: gar keine Antwort, ohne "r": Fehlerantwort.
     */
    private JSObject plugLesen(String ip, int unit, int connectMs, int readMs) {
        try (Socket so = new Socket()) {
            so.connect(new InetSocketAddress(ip, 502), connectMs);
            so.setSoTimeout(readMs);
            OutputStream out = so.getOutputStream();
            DataInputStream in = new DataInputStream(so.getInputStream());
            JSObject o = new JSObject();
            int[] w = frage4(out, in, unit, 30029, 9);
            if (w.length == 9) o.put("r", liste(w));
            try {
                int[] m = frage4(out, in, unit, 32768, 5);
                if (m.length == 5) o.put("m", liste(m));
                String code = ankerCode(frage4(out, in, unit, 30005, 8));   // nur der Modellcode, die Seriennummer selbst bleibt hier
                if (!code.isEmpty()) o.put("code", code);
            } catch (Exception ignored) { }
            return o;
        } catch (Exception e) {
            return null;
        }
    }

    // ---------- Anker Smart Meter Gen 2 und P1 Meter (Modbus TCP, Eugen 1.1.2027) ----------
    // Nur lesen: Eingangsregister (Funktion 4), Geraeteadresse 1, wie AZ_... in daten.h; dort stehen die Quellen. An keinem Geraet geprueft.
    private static String ankerZaehlerName(String code) {
        return code.equals("DNSL") || code.equals("DNSM") ? "Anker Smart Meter Gen 2" : code.equals("E33N") || code.equals("DMGU") ? "Anker P1 Meter" : "";
    }
    /** r10644 = Netz in W, + Bezug, - Einspeisung. Mit pruefen wird erst das Modell nachgesehen und der Rest fuer den Bericht gelesen. */
    private static JSObject ankerZaehlerLesen(String ip, int connectMs, int readMs, boolean pruefen) {
        try (Socket so = new Socket()) {
            so.connect(new InetSocketAddress(ip, 502), connectMs);
            so.setSoTimeout(readMs);
            OutputStream out = so.getOutputStream();
            DataInputStream in = new DataInputStream(so.getInputStream());
            JSObject o = new JSObject();
            if (pruefen) {
                String name = ankerZaehlerName(ankerCode(frage4(out, in, 1, 10702, 10)));   // nur der Modellcode, die Seriennummer selbst bleibt hier
                if (name.isEmpty()) return null;
                o.put("modell", name);
            }
            int[] w = frage4(out, in, 1, 10644, 2);
            if (w.length != 2) return null;
            o.put("r10644", (w[0] << 16) | w[1]);
            if (pruefen) try {
                int[] t = frage4(out, in, 1, 10630, 1); if (t.length == 1) o.put("r10630", t[0]);
                for (int reg : new int[] { 10638, 10640, 10642, 10656, 10664, 10675 }) { int[] v = frage4(out, in, 1, reg, 2); if (v.length == 2) o.put("r" + reg, (v[0] << 16) | v[1]); }
            } catch (Exception ignored) { }                   // die Leistung genuegt
            return o;
        } catch (Exception e) {
            return null;
        }
    }
    /** Anker Smart Meter fuer die laufende Anzeige, mit pruefen alles fuer den Bericht. */
    @PluginMethod
    public void ankerzaehler(PluginCall call) {
        final String ip = call.getString("ip", "");
        final boolean pruefen = Boolean.TRUE.equals(call.getBoolean("pruefen", false));
        new Thread(() -> {
            JSObject o = ip.isEmpty() ? null : ankerZaehlerLesen(ip, 2000, 2500, pruefen);
            if (o == null) call.reject("Port 502 antwortet nicht oder anderes Geraet"); else call.resolve(o);
        }).start();
    }

    /** Modellcode aus der Seriennummer: 17 Zeichen -> Stelle 4-7, 16 Zeichen -> Stelle 4-6 (Ankers ha-anker-solix-official, product_mapping.py). */
    private static String ankerCode(int[] r) {
        StringBuilder b = new StringBuilder();
        for (int v : r) for (int z : new int[] { v >> 8, v & 255 }) if (z > 32 && z < 127) b.append((char) z);
        return b.length() == 17 ? b.substring(3, 7) : b.length() == 16 ? b.substring(3, 6) : "";
    }

    private static String ankerName(String code) {
        switch (code) {
            case "DMWH": case "DMXU": case "E25H": return "Anker Solarbank Max AC";
            case "DN7M": case "DPM4": return "Anker Solarbank 4 Pro";
            case "DMY6": case "DN9U": case "DPTK": return "Anker Solarbank Max";
            case "DNMT": case "DPP5": case "DNN4": case "DRE4": case "E3DS": return "Anker XE";
            case "DLSF": case "DKL5": case "DM4F": return "Anker Power Dock";   // dieselben Register, meldet die ganze Anlage
            case "DNMS": case "DPP4": case "DNN3": return "Anker XE AC";
            default: return "Anker Solarbank";
        }
    }

    private static JSArray liste(int[] r) {
        JSArray v = new JSArray();
        for (int x : r) v.put(x);
        return v;
    }

    /** Eine Anfrage mit Funktion 4 auf offener Verbindung; leeres Feld bei Modbus-Fehlerantwort. */
    private static int[] frage4(OutputStream out, DataInputStream in, int unit, int start, int count) throws java.io.IOException {
        return frage(out, in, unit, 4, start, count);
    }
    private static int[] frage(OutputStream out, DataInputStream in, int unit, int fkt, int start, int count) throws java.io.IOException {
        out.write(new byte[] { 0, 1, 0, 0, 0, 6, (byte) unit, (byte) fkt, (byte) (start >> 8), (byte) start, (byte) (count >> 8), (byte) count });
        out.flush();
        byte[] head = new byte[8];
        in.readFully(head);
        if (head[2] != 0 || head[3] != 0) throw new java.io.IOException("kein Modbus");
        int fc = head[7] & 0xFF;
        if (fc == (0x80 | fkt)) { in.readUnsignedByte(); return new int[0]; }
        if (fc != fkt || in.readUnsignedByte() != 2 * count) throw new java.io.IOException("unerwartete Antwort");
        int[] regs = new int[count];
        for (int i = 0; i < count; i++) regs[i] = in.readUnsignedShort();
        return regs;
    }

    /** Sieht das nach einer Solarbank aus? Andere Modbus-Geraete antworten hier mit Fehler, lauter 0 oder 65535. */
    private static boolean ankerDa(JSObject o) {
        org.json.JSONArray a = o.optJSONArray("a");
        if (a == null || a.length() != 20 || a.optInt(14) > 100) return false;
        for (int i : new int[] { 2, 4, 8, 10, 12 }) {
            int v = (a.optInt(i) << 16) | a.optInt(i + 1);
            if (v <= -100000 || v >= 100000) return false;
        }
        boolean wert = false;
        for (int i = 0; i < 20; i++) if (a.optInt(i) != 0) wert = true;
        return wert;
    }

    /** Bericht als fertige E-Mail an den Entwickler oeffnen; abgeschickt wird erst vom Nutzer (Eugen 26.12.2026). */
    @PluginMethod
    public void mail(PluginCall call) {
        try {
            android.content.Intent m = new android.content.Intent(android.content.Intent.ACTION_SENDTO, android.net.Uri.parse("mailto:"));
            m.putExtra(android.content.Intent.EXTRA_EMAIL, new String[] { call.getString("an", "") });
            m.putExtra(android.content.Intent.EXTRA_SUBJECT, call.getString("betreff", "PV-Monitor"));
            m.putExtra(android.content.Intent.EXTRA_TEXT, call.getString("text", ""));
            m.addFlags(android.content.Intent.FLAG_ACTIVITY_NEW_TASK);
            getContext().startActivity(m);
            call.resolve();
        } catch (Exception e) {
            call.reject("Keine E-Mail-App");
        }
    }

    /** Ein einzelnes Geraet per IP erkennen, genau wie die Suche (Eugen 26.12.2026); leere Antwort: dort ist nichts Bekanntes. */
    @PluginMethod
    public void pruefe(PluginCall call) {
        final String ip = call.getString("ip", "");
        new Thread(() -> {
            JSObject ret = new JSObject();
            try { venusHorchen(1300); 
                PORT502.remove(ip);
                JSObject o = ip.isEmpty() ? null : probe(ip, 2500);
                if (o == null && PORT502.containsKey(ip)) { Map<String, JSObject> m = new LinkedHashMap<>(); foxNachfragen(m, java.util.Collections.singletonList(ip)); o = m.get(ip); }
                if (o != null) ret.put("geraet", o); } catch (Exception ignored) { }
            call.resolve(ret);
        }).start();
    }

    /** Nur fuer den Bericht: warum antwortet ein Geraet nicht? (Youris 3CT, 29.12.2026) Der WebView sagt dazu immer nur „Failed to fetch“. */
    @PluginMethod
    public void warum(PluginCall call) {
        final String ip = call.getString("ip", ""), pfad = call.getString("pfad", "/properties/report");
        final int port = call.getInt("port", 0);
        new Thread(() -> {
            JSArray a = new JSArray();
            if (ip.matches("\\d{1,3}(\\.\\d{1,3}){3}")) for (String z : grund(ip, pfad, port)) a.put(z);
            JSObject ret = new JSObject(); ret.put("zeilen", a); call.resolve(ret);
        }).start();
    }
    static List<String> grund(String ip, String pfad, int port) {
        List<String> l = new ArrayList<>();
        int[] ports = port > 0 && port != 80 ? new int[]{ 80, port } : new int[]{ 80 };
        for (int p : ports) {
            long t0 = System.nanoTime();
            try (Socket so = new Socket()) {
                so.connect(new InetSocketAddress(ip, p), 4000);
                l.add("Port " + p + ": offen nach " + (System.nanoTime() - t0) / 1000000 + " ms");
            } catch (Exception e) {
                l.add("Port " + p + ": " + e.getClass().getSimpleName() + " nach " + (System.nanoTime() - t0) / 1000000 + " ms, " + e.getMessage());
                continue;
            }
            HttpURLConnection c = null; t0 = System.nanoTime();
            try {
                c = (HttpURLConnection) new URL("http://" + ip + (p == 80 ? "" : ":" + p) + pfad).openConnection();
                c.setConnectTimeout(4000); c.setReadTimeout(8000);
                int code = c.getResponseCode();
                InputStream in = code < 400 ? c.getInputStream() : c.getErrorStream();
                byte[] b = new byte[160]; int n = 0, k;
                while (in != null && n < b.length && (k = in.read(b, n, b.length - n)) > 0) n += k;
                l.add("  Abfrage: HTTP " + code + " nach " + (System.nanoTime() - t0) / 1000000 + " ms, " + c.getContentType() + ", " + (n < b.length ? n + " Byte" : "mindestens " + n + " Byte"));
            } catch (Exception e) {
                l.add("  Abfrage: " + e.getClass().getSimpleName() + " nach " + (System.nanoTime() - t0) / 1000000 + " ms, " + e.getMessage());
            } finally { if (c != null) c.disconnect(); }
        }
        return l;
    }

    /** Rohwerte einer Anker Solarbank fuer die laufende Anzeige. */
    @PluginMethod
    public void anker(PluginCall call) {
        final String ip = call.getString("ip", "");
        new Thread(() -> {
            JSObject o = ip.isEmpty() ? null : ankerLesen(ip, 2500, 2500);
            if (o == null) call.reject("Port 502 antwortet nicht");
            else { o.put("da", ankerDa(o)); call.resolve(o); }
        }).start();
    }

    // ---------- Solakon ONE, FoxESS MQ2200 und Avocado 22 Pro (Modbus TCP, Eugen 31.12.2026) ----------
    // Nur lesen: Halteregister (Funktion 3), Geraeteadresse 1, dieselben Bloecke wie FOX_BLOCK/FOX_LANGSAM in daten.h.
    // Ausgewertet wird in index.html (foxRechnen). An keinem Geraet geprueft.
    private static final int[][] FOX_REG = { { 39118, 2 }, { 39134, 8 }, { 39168, 2 }, { 39216, 2 }, { 39237, 2 }, { 39279, 8 }, { 39424, 1 } };
    private static final int[][] FOX_LANGSAM = { { 38801, 1 }, { 46609, 5 }, { 37635, 1 } };
    private static final java.util.Map<String, Object[]> FOX_MERK = new java.util.concurrent.ConcurrentHashMap<>();   // ip -> { naechstes Mal, langsame Werte }

    /** Modelltext (30000) in Grossbuchstaben ohne Leer- und Trennzeichen; wie foxName() in daten.h. null: andere Bauart. */
    static String foxName(int[] r) {
        StringBuilder b = new StringBuilder();
        for (int v : r) for (int z : new int[] { v >> 8, v & 255 }) if (z > 32 && z < 127 && z != '-') b.append(Character.toUpperCase((char) z));
        String t = b.toString();
        if (t.contains("WF3000") || t.contains("SOLAKONONEPRO")) return "Solakon ONE Pro";
        if (t.contains("SOLAKON")) return "Solakon ONE";
        if (t.contains("AVOCADO")) return "FoxESS Avocado 22 Pro";
        if (t.contains("MQ2200")) return "FoxESS MQ2200";
        return null;
    }

    /** name und r (Register -> Werte). null: Port 502 zu, keine Antwort oder eine andere Bauart. */
    private static JSObject foxLesen(String ip, int connectMs, int readMs, boolean nurErkennen) {
        try (Socket so = new Socket()) {
            if (nurErkennen) Thread.sleep(300);              // die Verbindung davor erst loslassen
            so.connect(new InetSocketAddress(ip, 502), connectMs);
            so.setSoTimeout(readMs);
            OutputStream out = so.getOutputStream();
            DataInputStream in = new DataInputStream(so.getInputStream());
            String name = foxName(frage(out, in, 1, 3, 30000, 16));
            if (name == null) return null;
            JSObject o = new JSObject();
            o.put("name", name);
            if (nurErkennen) return o;
            JSObject r = new JSObject();
            for (int[] b : FOX_REG) { int[] w = frage(out, in, 1, 3, b[0], b[1]); if (w.length == b[1]) r.put("" + b[0], liste(w)); }
            long jetzt = android.os.SystemClock.elapsedRealtime();
            Object[] alt = FOX_MERK.get(ip);
            JSObject l = alt == null ? new JSObject() : (JSObject) alt[1];
            if (alt == null || jetzt >= (Long) alt[0]) {     // aendert sich selten: hoechstens einmal je Minute
                long pause = 60000;
                try { for (int[] b : FOX_LANGSAM) { int[] w = frage(out, in, 1, 3, b[0], b[1]); if (w.length == b[1]) l.put("" + b[0], liste(w)); } }
                catch (Exception e) { pause = 600000; }
                FOX_MERK.put(ip, new Object[] { jetzt + pause, l });
            }
            for (int[] b : FOX_LANGSAM) if (l.has("" + b[0])) r.put("" + b[0], l.opt("" + b[0]));
            o.put("r", r);
            return o;
        } catch (Exception e) {
            return null;
        }
    }

    /** Rohwerte eines Solakon ONE oder baugleichen Speichers fuer die laufende Anzeige. */
    @PluginMethod
    public void fox(PluginCall call) {
        final String ip = call.getString("ip", "");
        new Thread(() -> {
            JSObject o = ip.isEmpty() ? null : foxLesen(ip, 2500, 2500, false);
            if (o == null) call.reject("Port 502 antwortet nicht oder anderes Geraet");
            else call.resolve(o);
        }).start();
    }

    // ---------- Marstek Venus A, D und E 3.0 (Modbus TCP am LAN-Anschluss, Eugen 31.12.2026) ----------
    // Nur lesen: Halteregister (Funktion 3), Geraeteadresse 1, dieselben Bloecke wie MK_BLOCK/MK_LANGSAM in daten.h; dort stehen Quellen
    // und Regeln (nur eine Verbindung, keine fremden Register, kleine Pausen). Ausgewertet wird in index.html (venusRechnen). An keinem Geraet geprueft.
    private static final int[][] MK_REG = { { 30001, 1 }, { 30006, 1 }, { 32104, 1 }, { 32302, 1 }, { 30037, 4 } };
    private static final int[] MK_LANGSAM = { 32105, 35000, 30303, 32300 };
    private static final java.util.Map<String, String> VENUS_NAME = new java.util.concurrent.ConcurrentHashMap<>();   // ip -> Modell
    private static final java.util.Map<String, Long> VENUS_ZEIT = new java.util.concurrent.ConcurrentHashMap<>();     // ip -> zuletzt gehoert
    private static final java.util.Map<String, Object[]> MK_MERK = new java.util.concurrent.ConcurrentHashMap<>();    // ip -> { naechstes Mal, langsame Werte }

    /** Modellkennung aus 31000 oder dem Rundruf; wie venusName() in daten.h. null: andere Bauart. */
    static String venusName(String t) {
        return t.startsWith("VNSE3") ? "Marstek Venus E 3.0" : t.startsWith("VNSA") ? "Marstek Venus A" : t.startsWith("VNSD") ? "Marstek Venus D" : null;
    }
    /** Rundruf des Speichers: 0x01 0x02 "50|VNSD-0|...". Wie venusRuf() in daten.h. */
    static String venusRuf(byte[] p, int n) {
        if (n < 8 || p[0] != 1 || p[1] != 2) return null;
        String[] t = new String(p, 2, n - 2, java.nio.charset.StandardCharsets.ISO_8859_1).split("\\|", 3);
        return t.length < 3 ? null : venusName(t[1]);
    }
    /** Name, wenn sich der Speicher in der letzten Minute gemeldet hat. Laenger her: nur ohne Webserver, sonst hat der Router die Adresse neu vergeben. */
    private static String venusGehoert(String ip, boolean web) {
        Long z = VENUS_ZEIT.get(ip);
        return !web || (z != null && System.currentTimeMillis() - z < 60000) ? VENUS_NAME.get(ip) : null;
    }
    /** Hoert eine Weile an Port 12345 zu und merkt sich die Speicher. Fragt nichts. */
    private void venusHorchen(int ms) {
        WifiManager.MulticastLock lock = null;
        try (java.net.DatagramSocket so = new java.net.DatagramSocket(null)) {
            WifiManager wm = (WifiManager) getContext().getApplicationContext().getSystemService(Context.WIFI_SERVICE);
            if (wm != null) { lock = wm.createMulticastLock("venus"); lock.setReferenceCounted(false); lock.acquire(); }
            so.setReuseAddress(true); so.setBroadcast(true);
            so.bind(new InetSocketAddress(12345));
            byte[] b = new byte[256];
            for (long ende = System.currentTimeMillis() + ms, rest; (rest = ende - System.currentTimeMillis()) > 0; ) {
                so.setSoTimeout((int) rest);
                java.net.DatagramPacket p = new java.net.DatagramPacket(b, b.length);
                so.receive(p);
                String name = venusRuf(b, p.getLength());
                if (name != null) { String ip = p.getAddress().getHostAddress(); VENUS_NAME.put(ip, name); VENUS_ZEIT.put(ip, System.currentTimeMillis()); }
            }
        } catch (Exception ignored) {                        // Zeit um oder Port belegt
        } finally { if (lock != null && lock.isHeld()) lock.release(); }
    }

    /** name und r (Register -> Werte). null: Port 502 zu oder belegt, keine Antwort oder eine andere Bauart. */
    private static JSObject venusLesen(String ip, int connectMs, int readMs, boolean nurErkennen) {
        try (Socket so = new Socket()) {
            if (nurErkennen) Thread.sleep(400);              // die Verbindung davor erst loslassen
            so.connect(new InetSocketAddress(ip, 502), connectMs);
            so.setSoTimeout(readMs);
            OutputStream out = so.getOutputStream();
            DataInputStream in = new DataInputStream(so.getInputStream());
            String name = VENUS_NAME.get(ip);
            if (name == null) {
                StringBuilder t = new StringBuilder();
                for (int v : frage(out, in, 1, 3, 31000, 10)) for (int z : new int[] { v >> 8, v & 255 }) if (z > 32 && z < 127) t.append((char) z);
                name = venusName(t.toString());
                if (name == null) return null;
                VENUS_NAME.put(ip, name);
                Thread.sleep(60);
            }
            JSObject o = new JSObject();
            o.put("name", name);
            if (nurErkennen) return o;
            JSObject r = new JSObject();
            boolean e3 = name.equals("Marstek Venus E 3.0");
            for (int[] b : MK_REG) {
                if (e3 && b[0] == 30037) continue;           // kein Solareingang
                int reg = e3 && b[0] == 32104 ? 34002 : b[0];
                int[] w = frage(out, in, 1, 3, reg, b[1]);
                if (w.length == b[1]) r.put("" + reg, liste(w));
                Thread.sleep(60);
            }
            long jetzt = android.os.SystemClock.elapsedRealtime();
            Object[] alt = MK_MERK.get(ip);
            JSObject l = alt == null ? new JSObject() : (JSObject) alt[1];
            if (alt == null || jetzt >= (Long) alt[0]) {     // aendert sich selten: hoechstens einmal je Minute
                try { for (int b : MK_LANGSAM) { int[] w = frage(out, in, 1, 3, b, 1); if (w.length == 1) l.put("" + b, liste(w)); Thread.sleep(60); } } catch (java.io.IOException ignored) { }
                MK_MERK.put(ip, new Object[] { jetzt + 60000, l });
            }
            for (int b : MK_LANGSAM) if (l.has("" + b)) r.put("" + b, l.opt("" + b));
            o.put("r", r);
            return o;
        } catch (Exception e) {
            return null;
        }
    }

    /** Rohwerte eines Marstek Venus fuer die laufende Anzeige. */
    @PluginMethod
    public void venus(PluginCall call) {
        final String ip = call.getString("ip", "");
        new Thread(() -> {
            JSObject o = ip.isEmpty() ? null : venusLesen(ip, 2500, 2500, false);
            if (o == null) call.reject("Port 502 antwortet nicht, ist belegt oder anderes Geraet");
            else call.resolve(o);
        }).start();
    }

    /** Anker Smart Plug fuer die laufende Anzeige: nur Schaltzustand und Leistung (30029, 30030). */
    @PluginMethod
    public void plug(PluginCall call) {
        final String ip = call.getString("ip", "");
        new Thread(() -> {
            try (Socket so = new Socket()) {
                so.connect(new InetSocketAddress(ip, 502), 2000);
                so.setSoTimeout(2500);
                int[] r = frage4(so.getOutputStream(), new DataInputStream(so.getInputStream()), 1, 30029, 2);
                if (r.length != 2) { call.reject("kein Smart Plug"); return; }
                JSObject o = new JSObject(); o.put("r", liste(r)); call.resolve(o);
            } catch (Exception e) { call.reject("Port 502 antwortet nicht"); }
        }).start();
    }

    /** SMA fuer die laufende Anzeige: nur die AC-Leistung (30775). Ohne unit wird die Geraeteadresse erst nachgesehen. */
    @PluginMethod
    public void sma(PluginCall call) {
        final String ip = call.getString("ip", "");
        final int vorgabe = call.getInt("unit", 0);
        new Thread(() -> {
            int unit = vorgabe > 0 ? vorgabe : smaAdresse(ip);
            int[] r = modbusRead(ip, unit, 30775, 2, 2000, 2500);
            if (r == null || r.length != 2) { call.reject("SMA antwortet nicht"); return; }
            JSObject o = new JSObject(); o.put("unit", unit); o.put("r30775", ((long) r[0] << 16) | r[1]); call.resolve(o);
        }).start();
    }
    /** Huawei fuer die laufende Anzeige: nur die AC-Leistung (32080). Ohne unit (-1) werden erst Modell und Akku geprueft. */
    @PluginMethod
    public void huawei(PluginCall call) {
        final String ip = call.getString("ip", "");
        final int unit = call.getInt("unit", -1);
        new Thread(() -> {
            JSObject o = null;
            if (unit < 0) {
                o = huaweiLesen(ip, true);
                if (o != null && (!o.has("r32080") || o.optLong("r37000", -1) != 0)) o = null;
            } else synchronized (HUAWEI_SPERRE) {
                try (Socket so = new Socket()) {
                    so.connect(new InetSocketAddress(ip, 502), 2000);
                    so.setSoTimeout(2500);
                    Thread.sleep(1500);
                    int[] r = frage(so.getOutputStream(), new DataInputStream(so.getInputStream()), unit, 3, 32080, 2);
                    if (r.length == 2) { o = new JSObject(); o.put("unit", unit); o.put("r32080", ((long) r[0] << 16) | r[1]); }
                } catch (Exception ignored) { }
            }
            if (o == null) call.reject("Huawei antwortet nicht"); else call.resolve(o);
        }).start();
    }
    // ---------- FoxESS H3 Smart und H3-Pro als Solarquelle (HLP2, 1.1.2027) ----------
    // Nur lesen: Halteregister (Funktion 3), Geraeteadresse 247, alles auf einer Verbindung. Register, Quellen und Regeln stehen in daten.h (FXW_...).
    // Fuer den Bericht dazu: Leistung je Modulstrang (39279, W), Akku: Zustand 1 und 2, Ladestand, Leistung
    private static final int[][] FOXWR_REG = { { 39134, 2 }, { 37002, 1 }, { 37612, 1 }, { 37700, 1 }, { 39237, 2 }, { 39279, 2 }, { 39281, 2 }, { 39283, 2 }, { 39285, 2 } };
    private static final int FOXWR_KURZ = 3;                         // so viele davon bei Suche und Anzeige

    /** Modelltext (30000) in Grossbuchstaben ohne Leerzeichen. */
    static String foxWrText(int[] r) {
        StringBuilder s = new StringBuilder();
        for (int v : r) for (int z : new int[] { v >> 8, v & 255 }) if (z > 32 && z < 127) s.append((char) z);
        return s.toString().toUpperCase(java.util.Locale.ROOT);
    }
    /** H3 Smart, H3-Pro und baugleiche mit denselben Registern (Liste aus foxess_modbus, inverter_profiles.py); wie foxWrDa() in daten.h. */
    static boolean foxWrDa(String t) {
        return t.matches("H3-[0-9.]+-(SMART|M).*|[HP]3-PRO-[0-9].*|P3-[0-9.]+-SH.*|SK-HWR-[0-9.]+SMART.*|AXPLUS.*|1K5-HI-[0-9].*");
    }
    // Warum ein Geraet mit offenem Port 502 unerkannt blieb, fuer den Bericht (Michael, 1.1.2027). ip -> Grund
    private static final Map<String, String> PORT502 = new java.util.concurrent.ConcurrentHashMap<>();

    /**
     * Auf Fragen, die er nicht kennt, schweigt der Fox, statt einen Fehler zu melden (foxess_modbus, Issue 1201). Darum kommt die Leistung zuerst,
     * und nach jedem Schweigen gibt es eine neue Verbindung, sonst passte die naechste Antwort nicht mehr zur Frage.
     */
    private static JSObject foxWrLesen(String ip, boolean kurz) {
        Socket so = null;
        try {
            if (kurz) Thread.sleep(300);                             // die Verbindung davor erst loslassen
            so = foxWrAuf(ip);
            OutputStream out = so.getOutputStream(); DataInputStream in = new DataInputStream(so.getInputStream());
            int[] roh = frage(out, in, 247, 3, 30000, 15);
            String name = foxWrText(roh);
            if (!foxWrDa(name)) {
                // Unbekannter Name (Michael, 1.1.2027): Hat er AC-Leistung, Modulleistung und Akkuleistung an genau diesen Stellen, ist er baugleich
                String gekuerzt = name.replaceAll("[A-Z0-9]{11,}", "…"), werte = "";
                boolean alle = !name.startsWith("SUN");
                for (int reg : new int[] { 39134, 39279, 39237 }) {
                    int[] r; try { r = frage(out, in, 247, 3, reg, 2); } catch (Exception e) { werte += " " + reg + ":stumm"; alle = false; break; }
                    if (r.length != 2) { werte += " " + reg + ":Fehler"; alle = false; } else werte += " " + reg + ":" + ((r[0] << 16) | r[1]);
                }
                PORT502.put(ip, "antwortet, Name " + (roh.length == 0 ? "nicht lesbar" : "\"" + gekuerzt + "\"") + "," + werte);
                if (!alle) return null;
                name = gekuerzt.isEmpty() ? "ohne Namen" : gekuerzt;
            }
            JSObject o = new JSObject();
            o.put("modell", name);
            for (int i = 0; i < (kurz ? FOXWR_KURZ : FOXWR_REG.length); i++) {
                int[] b = FOXWR_REG[i], r;
                try {
                    if (so == null) { Thread.sleep(300); so = foxWrAuf(ip); }
                    r = frage(so.getOutputStream(), new DataInputStream(so.getInputStream()), 247, 3, b[0], b[1]);
                } catch (Exception e) {
                    if (so != null) try { so.close(); } catch (Exception ignored) { }
                    so = null;
                    if (b[0] == 39134) { PORT502.put(ip, "Fox erkannt, Leistung nicht lesbar"); return null; }
                    continue;
                }
                if (r.length == b[1]) o.put("r" + b[0], b[1] == 2 ? ((long) r[0] << 16) | r[1] : (long) r[0]);
            }
            PORT502.remove(ip);
            return o;
        } catch (java.net.SocketTimeoutException e) { if (so != null && so.isConnected()) PORT502.put(ip, "nimmt die Verbindung an, antwortet nicht");
        } catch (java.io.EOFException e) { PORT502.put(ip, "legt sofort wieder auf, vermutlich ist schon ein anderes Geraet verbunden");
        } catch (Exception e) { if (so != null && so.isConnected()) PORT502.put(ip, "bricht die Verbindung ab, vermutlich ist schon ein anderes Geraet verbunden");
        } finally { if (so != null) try { so.close(); } catch (Exception ignored) { } }
        return null;
    }
    private static Socket foxWrAuf(String ip) throws java.io.IOException {
        Socket so = new Socket();
        try { so.connect(new InetSocketAddress(ip, 502), 2000); so.setSoTimeout(4000); return so; }
        catch (java.io.IOException e) { so.close(); throw e; }
    }
    /** Nur ohne Akku: Sonst mischte der Ausgang Solar- und Akkustrom. Wie foxWrAkku() in daten.h. */
    private static boolean foxWrGeht(JSObject o) {
        if (o == null || !o.has("r39134")) return false;
        long soc = o.optLong("r37612", 0);
        return o.has("r37002") ? o.optLong("r37002") != 1 : soc < 1 || soc > 100;
    }
    private static JSObject foxWrFund(String ip, JSObject f) {
        JSObject o = new JSObject();
        o.put("ip", ip); o.put("sn", ""); o.put("product", ""); o.put("meter", false);
        o.put("art", "shellypv"); o.put("modell", "Fox Modbus"); o.put("unit", 247); o.put("roh", f.toString());
        return o;
    }
    /** Fox fuer die laufende Anzeige: nur die AC-Leistung (39134). Mit pruefen werden erst Modell und Akku nachgesehen. */
    @PluginMethod
    public void foxwr(PluginCall call) {
        final String ip = call.getString("ip", "");
        final boolean pruefen = Boolean.TRUE.equals(call.getBoolean("pruefen", true));
        new Thread(() -> {
            JSObject o = null;
            if (pruefen) { o = foxWrLesen(ip, true); if (!foxWrGeht(o)) o = null; }
            else {
                int[] r = modbusRead(ip, 247, 39134, 2, 2000, 2500);
                if (r != null && r.length == 2) { o = new JSObject(); o.put("r39134", ((long) r[0] << 16) | r[1]); }
            }
            if (o == null) call.reject("Fox antwortet nicht"); else call.resolve(o);
        }).start();
    }
    private int smaAdresse(String ip) {
        int[] k = modbusRead(ip, 1, 42109, 4, 1200, 2500);          // Seriennummer (2), SusyID, Geraeteadresse
        return k != null && k.length == 4 && k[3] >= 3 && k[3] <= 123 ? k[3] : 3;
    }

    /** Marstek-Speicher im WLAN suchen und auslesen, nur fuer den Bericht. Was dabei zu beachten ist, steht in Marstek.java. */
    @PluginMethod
    public void marstek(PluginCall call) {
        new Thread(() -> {
            WifiManager wm = (WifiManager) getContext().getApplicationContext().getSystemService(Context.WIFI_SERVICE);
            WifiManager.MulticastLock lock = null;
            try {
                if (wm != null) { lock = wm.createMulticastLock("marstek"); lock.setReferenceCounted(false); lock.acquire(); }
                int[] net = ownIpv4();
                if (net == null) { call.reject("kein WLAN"); return; }
                JSArray arr = new JSArray();
                for (Marstek.Geraet g : Marstek.lesen(new String[]{ rundrufAdresse(net), "255.255.255.255" }, ipStr(net[0]), Marstek.PORT, 1000)) {
                    JSObject o = new JSObject(), w = new JSObject();
                    o.put("ip", g.ip); o.put("name", g.name); o.put("version", g.version); o.put("sperre", g.sperre);
                    for (Map.Entry<String, String> e : g.antworten.entrySet()) w.put(e.getKey(), e.getValue());
                    o.put("werte", w);
                    arr.put(o);
                }
                JSObject ret = new JSObject(); ret.put("geraete", arr); call.resolve(ret);
            } catch (Exception e) {
                call.reject(e.getMessage() == null ? e.toString() : e.getMessage());
            } finally {
                if (lock != null && lock.isHeld()) lock.release();
            }
        }).start();
    }

    // SMA-Profil: Geraeteklasse, Geraetetyp, AC-Leistung (W), Gesamtertrag (kWh), Tagesertrag (Wh)
    private static final int[] SMA_REG = { 30051, 30053, 30775, 30531, 30535 };

    /**
     * SMA-Wechselrichter (Frank, 23.12.2026), nur lesen. Er antwortet nicht unter Adresse 1, sondern ab Werk unter 3;
     * Adresse 1, Register 42109 nennt die eingestellte. SMA wuenscht hoechstens fuenf Werte je Abfrage.
     * Rueckgabe null: kein SMA.
     */
    private JSObject smaLesen(String ip) {
        int unit = smaAdresse(ip);
        JSObject o = new JSObject();
        o.put("unit", unit);
        for (int i = 0; i < SMA_REG.length; i++) {
            int[] r = modbusRead(ip, unit, SMA_REG[i], 2, 1200, 2500);
            boolean da = r != null && r.length == 2;
            long v = da ? ((long) r[0] << 16) | r[1] : 0;
            if (i == 0 && (!da || v < 8000 || v > 8199)) return null;   // Geraeteklassen bei SMA: 8001 = Solar-Wechselrichter
            if (da) o.put("r" + SMA_REG[i], v);
        }
        return o;
    }

    // Huawei: Eingangsleistung (W), AC-Leistung (W), Status, Gesamt- und Tagesertrag (kWh/100), Akku: Status und Leistung, Zaehler: Status und Leistung
    private static final int[][] HUAWEI_REG = { { 32064, 2 }, { 32080, 2 }, { 32089, 1 }, { 32106, 2 }, { 32114, 2 }, { 37000, 1 }, { 37001, 2 }, { 37100, 1 }, { 37113, 2 } };

    private static boolean offen(String ip, int port, int ms) {
        try (Socket so = new Socket()) { so.connect(new InetSocketAddress(ip, port), ms); return true; } catch (Exception e) { return false; }
    }

    /**
     * Huawei SUN2000 ueber den SDongle (DerRenz, Forum 29.12.2026), nur lesen. Der Dongle vertraegt
     * eine einzige Verbindung und braucht nach dem Verbinden 1 bis 2 s (openHAB- und Home-Assistant-Forum), deshalb alles
     * nacheinander auf einer Verbindung. Geraeteadresse meist 1, am eigenen WLAN des Wechselrichters 0.
     * Erkannt am Modellnamen (30000, Text "SUN2000-..."). Die Seriennummer (30015) wird nicht gelesen. Rueckgabe null: kein Huawei.
     */
    private static final Object HUAWEI_SPERRE = new Object();       // Suche, Anzeige und Bericht nie gleichzeitig am Dongle
    private static JSObject huaweiLesen(String ip, boolean nurErkennen) {
        synchronized (HUAWEI_SPERRE) { return huaweiFragen(ip, nurErkennen); }
    }
    private static final int[][] HUAWEI_KURZ = { { 37000, 1 }, { 32080, 2 } };
    private static JSObject huaweiFragen(String ip, boolean nurErkennen) {
        for (int unit : new int[] { 1, 0 }) try (Socket so = new Socket()) {
            Thread.sleep(400);                                       // der Dongle muss die Verbindung davor erst loslassen
            so.connect(new InetSocketAddress(ip, 502), 1500);
            so.setSoTimeout(nurErkennen ? 2500 : 5000);
            Thread.sleep(1500);
            OutputStream out = so.getOutputStream();
            DataInputStream in = new DataInputStream(so.getInputStream());
            StringBuilder name = new StringBuilder();
            for (int v : frage(out, in, unit, 3, 30000, 15)) for (int z : new int[] { v >> 8, v & 255 }) if (z > 32 && z < 127) name.append((char) z);
            if (name.indexOf("SUN") != 0) continue;
            JSObject o = new JSObject();
            o.put("unit", unit);
            o.put("modell", name.toString());
            for (int[] b : nurErkennen ? HUAWEI_KURZ : HUAWEI_REG) {
                Thread.sleep(nurErkennen ? 100 : 300);
                int[] r;
                try { r = frage(out, in, unit, 3, b[0], b[1]); } catch (Exception e) { o.put("abbruch", b[0]); break; }   // danach passt keine Antwort mehr zur Frage
                if (r.length == b[1]) o.put("r" + b[0], b[1] == 2 ? ((long) r[0] << 16) | r[1] : (long) r[0]);
            }
            return o;
        } catch (Exception ignored) { }
        return null;
    }

    /**
     * Liest mehrere Registerbloecke roh aus – fuer den Diagnosebericht. Welche Register
     * ein GoodWe-Geraet fuehrt, wissen wir noch nicht; deshalb werden die ueblichen
     * Bereiche abgefragt und unausgewertet zurueckgegeben.
     */
    @PluginMethod
    public void modbus(PluginCall call) {
        final String ip = call.getString("ip", "");
        new Thread(() -> {
            try {
                if (ip.isEmpty()) { call.reject("keine IP"); return; }
                int unit = call.getInt("unit", 0) > 0 ? call.getInt("unit", 1) : modbusUnit(ip);
                JSObject ret = new JSObject();
                ret.put("ip", ip);
                ret.put("unit", unit);
                JSObject fwr = unit == 247 ? foxWrLesen(ip, false) : null;       // unter 247 antwortet kein Huawei
                if (fwr != null) { ret.put("foxwr", fwr); ret.put("blocks", new JSArray()); call.resolve(ret); return; }
                JSObject huawei = huaweiLesen(ip, false);  // zuerst: Der Dongle verwechselt Anfragen, wenn viele Verbindungen kommen
                if (huawei != null) {
                    ret.put("huawei", huawei); ret.put("blocks", new JSArray()); call.resolve(ret); return;
                }
                if (unit < 0) { ret.put("blocks", new JSArray()); call.resolve(ret); return; }
                if (unit != 247) fwr = foxWrLesen(ip, false);
                if (fwr != null) { ret.put("foxwr", fwr); ret.put("blocks", new JSArray()); call.resolve(ret); return; }
                JSObject anker = ankerLesen(ip, 1200, 2500);
                if (anker != null && anker.has("a")) ret.put("anker", anker);   // nicht erkannt, aber mit Antwort: roh in den Bericht
                JSObject sma = smaLesen(ip);
                if (sma != null) {                         // SMA erkannt: die GoodWe-Bereiche gibt es dort nicht
                    ret.put("sma", sma); ret.put("blocks", new JSArray()); call.resolve(ret); return;
                }
                JSObject stecker = plugLesen(ip, unit, 1200, 2500);
                if (stecker != null) {
                    ret.put("plug", stecker);
                    if (stecker.has("r")) { ret.put("blocks", new JSArray()); call.resolve(ret); return; }
                }
                int[][] bereiche = {
                    { 35000, 32 },    // Geraetetyp, Seriennummer, oft als Text
                    { 35100, 125 },   // Laufzeitwerte 1
                    { 35225, 125 },   // Laufzeitwerte 2
                    { 36000, 60 },    // Akku
                    { 37000, 30 }     // Zaehler
                };
                JSArray arr = new JSArray();
                for (int[] b : bereiche) {
                    JSObject o = new JSObject();
                    o.put("start", b[0]);
                    o.put("count", b[1]);
                    int[] r = modbusRead(ip, unit, b[0], b[1], 1200, 2500);
                    if (r == null) o.put("error", "keine Antwort");
                    else if (r.length == 0) o.put("error", "Modbus-Fehlerantwort");
                    else {
                        JSArray v = new JSArray();
                        for (int x : r) v.put(x);
                        o.put("regs", v);
                    }
                    arr.put(o);
                }
                ret.put("blocks", arr);
                call.resolve(ret);
            } catch (Exception e) {
                call.reject(e.getMessage() == null ? e.toString() : e.getMessage());
            }
        }).start();
    }

    private static String read(InputStream in) throws java.io.IOException {
        try (InputStream is = in) {
            ByteArrayOutputStream bo = new ByteArrayOutputStream();
            byte[] buf = new byte[8192];
            int n;
            while ((n = is.read(buf)) > 0) {
                bo.write(buf, 0, n);
                if (bo.size() > 300000) break;
            }
            return bo.toString("UTF-8");
        }
    }

    // ---------- GoodWe-Dongle per Rundruf ----------

    /**
     * Fragt GoodWe-WLAN-Module so ab, wie es die Bibliothek "goodwe" tut: der Text
     * WIFIKIT-214028-READ als UDP-Rundruf auf Port 48899. Ein Modul antwortet mit
     * seiner Adresse. Steht in der Antwort dtls_port:8899, laeuft die neuere
     * verschluesselte Firmware, bei der einfaches UDP auf 8899 nicht mehr geht.
     *
     * Der Rundruf hilft genau dann, wenn Port 502 zu ist: so sehen wir, ob ueberhaupt
     * ein Dongle im Netz haengt, statt nur "nichts gefunden" melden zu koennen.
     */
    private List<JSObject> wifikit(int[] net, int wartenMs) {
        Map<String, JSObject> aus = new LinkedHashMap<>();
        DatagramSocket so = null;
        try {
            so = new DatagramSocket();
            so.setBroadcast(true);
            so.setSoTimeout(250);
            byte[] frage = "WIFIKIT-214028-READ".getBytes(StandardCharsets.US_ASCII);
            for (String ziel : new String[] { rundrufAdresse(net), "255.255.255.255" }) {
                if (ziel == null) continue;
                try {
                    so.send(new DatagramPacket(frage, frage.length, InetAddress.getByName(ziel), 48899));
                } catch (Exception ignored) { }
            }
            long ende = System.currentTimeMillis() + Math.max(300, wartenMs);
            byte[] puffer = new byte[1024];
            while (System.currentTimeMillis() < ende) {
                try {
                    DatagramPacket p = new DatagramPacket(puffer, puffer.length);
                    so.receive(p);
                    String text = new String(p.getData(), 0, p.getLength(), StandardCharsets.US_ASCII).trim();
                    if (text.isEmpty()) continue;
                    String ip = p.getAddress().getHostAddress();
                    if (ip.equals(ipStr(net[0]))) continue;          // eigenes Echo
                    JSObject o = new JSObject();
                    o.put("ip", ip);
                    o.put("antwort", text);
                    o.put("dtls", text.toLowerCase().contains("dtls"));
                    aus.put(ip, o);
                } catch (java.net.SocketTimeoutException weiter) {
                    // noch nichts da – bis zum Ende der Wartezeit erneut lauschen
                } catch (Exception e) {
                    break;
                }
            }
        } catch (Exception ignored) {
        } finally {
            if (so != null) so.close();
        }
        return new ArrayList<>(aus.values());
    }

    /** Rundruf-Adresse des eigenen Netzes, bei einem /24 also z. B. 192.168.178.255. */
    private static String rundrufAdresse(int[] net) {
        int prefix = Math.max(net[1], 8);
        if (prefix >= 31) return null;
        int mask = -1 << (32 - prefix);
        return ipStr((net[0] & mask) | ~mask);
    }

    // ---------- eigene WLAN-Adresse ----------
    private static boolean privat(int a) {
        int o1 = a >>> 24, o2 = (a >>> 16) & 255;
        return o1 == 10 || (o1 == 172 && o2 >= 16 && o2 < 32) || (o1 == 192 && o2 == 168);
    }
    /**
     * Weitere Heimnetze zu je 254 Adressen, hoechstens vier. ZenUser9P686b5, 23.12.2026: Seit VPN-Netze uebersprungen werden
     * (Epicuros), fand die Suche unterwegs ueber WireGuard nichts mehr. Reihenfolge: Netze bekannter Geraete, dann die ins VPN
     * geleiteten Netze, dann die eigene VPN-Adresse. Nur private Adressen, damit Werbeblocker (192.0.2.x) nicht zaehlen.
     */
    private List<Integer> zusatzNetze(JSArray nahe, int[] wlan) {
        java.util.LinkedHashSet<Integer> m = new java.util.LinkedHashSet<>();
        for (int i = 0; nahe != null && i < nahe.length(); i++) {
            String ip = nahe.optString(i, "");
            if (!ip.matches("\\d{1,3}(\\.\\d{1,3}){3}")) continue;       // nur Ziffern, nie eine Namensaufloesung
            try { m.add(toInt(InetAddress.getByName(ip)) & (-1 << 8)); } catch (Exception ignored) { }
        }
        List<Integer> eigene = new ArrayList<>();
        try {
            ConnectivityManager cm = (ConnectivityManager) getContext().getSystemService(Context.CONNECTIVITY_SERVICE);
            for (Network n : cm.getAllNetworks()) {
                NetworkCapabilities nc = cm.getNetworkCapabilities(n);
                if (nc == null || !nc.hasTransport(NetworkCapabilities.TRANSPORT_VPN)) continue;
                LinkProperties lp = cm.getLinkProperties(n);
                if (lp == null) continue;
                for (android.net.RouteInfo ri : lp.getRoutes()) {
                    android.net.IpPrefix d = ri.getDestination();
                    if (d == null || !(d.getAddress() instanceof Inet4Address) || d.getPrefixLength() < 22) continue;
                    int von = toInt(d.getAddress()) & (-1 << 8), teile = d.getPrefixLength() >= 24 ? 1 : 1 << (24 - d.getPrefixLength());
                    for (int i = 0; i < teile; i++) m.add(von + (i << 8));
                }
                for (LinkAddress la : lp.getLinkAddresses())
                    if (la.getAddress() instanceof Inet4Address) eigene.add(toInt(la.getAddress()) & (-1 << 8));
            }
        } catch (Exception ignored) { }
        m.addAll(eigene);
        List<Integer> l = new ArrayList<>();
        for (int n : m) {
            boolean schon = wlan != null && (n & (-1 << Math.max(8, 32 - Math.max(wlan[1], 22)))) == (wlan[0] & (-1 << Math.max(8, 32 - Math.max(wlan[1], 22))));
            if (privat(n) && !schon && l.size() < 4) l.add(n);
        }
        return l;
    }

    private int[] ownIpv4() {
        try {
            ConnectivityManager cm = (ConnectivityManager) getContext().getSystemService(Context.CONNECTIVITY_SERVICE);
            for (Network n : cm.getAllNetworks()) {
                NetworkCapabilities nc = cm.getNetworkCapabilities(n);
                if (nc == null || !nc.hasTransport(NetworkCapabilities.TRANSPORT_WIFI)) continue;
                // Ein VPN (auch Werbeblocker auf dem Handy) meldet sich zusaetzlich als WLAN, hat aber ein eigenes, leeres Netz.
                // Epicuros, 22.12.: abgesucht wurde 192.0.2.0/24 statt 192.168.1.0/24, der Speicher fehlte deshalb immer.
                if (nc.hasTransport(NetworkCapabilities.TRANSPORT_VPN)) continue;
                LinkProperties lp = cm.getLinkProperties(n);
                if (lp == null) continue;
                for (LinkAddress la : lp.getLinkAddresses()) {
                    InetAddress a = la.getAddress();
                    if (a instanceof Inet4Address && !a.isLoopbackAddress()) return new int[]{toInt(a), la.getPrefixLength()};
                }
            }
        } catch (Exception ignored) { }
        try {   // Rückfall: Netzwerkschnittstelle "wlan…"
            for (NetworkInterface ni : Collections.list(NetworkInterface.getNetworkInterfaces())) {
                if (!ni.isUp() || !ni.getName().startsWith("wlan")) continue;
                for (java.net.InterfaceAddress ia : ni.getInterfaceAddresses()) {
                    if (ia.getAddress() instanceof Inet4Address) return new int[]{toInt(ia.getAddress()), ia.getNetworkPrefixLength()};
                }
            }
        } catch (Exception ignored) { }
        return null;
    }

    private static int toInt(InetAddress a) {
        byte[] b = a.getAddress();
        return ((b[0] & 255) << 24) | ((b[1] & 255) << 16) | ((b[2] & 255) << 8) | (b[3] & 255);
    }

    private static String ipStr(int a) {
        return ((a >>> 24) & 255) + "." + ((a >>> 16) & 255) + "." + ((a >>> 8) & 255) + "." + (a & 255);
    }
}
