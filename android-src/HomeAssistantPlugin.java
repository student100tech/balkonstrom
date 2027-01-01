package de.elektroautonews.balkonstrom;

import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import android.net.nsd.NsdManager;
import android.net.nsd.NsdServiceInfo;
import android.net.wifi.WifiManager;
import android.os.Bundle;
import com.getcapacitor.JSArray;
import com.getcapacitor.JSObject;
import com.getcapacitor.Plugin;
import com.getcapacitor.PluginCall;
import com.getcapacitor.PluginMethod;
import com.getcapacitor.annotation.CapacitorPlugin;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.net.Inet4Address;
import java.net.InetAddress;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.LinkedBlockingQueue;
import java.util.concurrent.TimeUnit;
import org.json.JSONObject;

/**
 * Home Assistant als Quelle (Eugen, 1.1.2027): finden, einmal anmelden, Werte lesen. Die App liest nur mit.
 * Protokoll und Anmeldung stecken in HaVerbindung.java (ohne Android, darum am PC pruefbar), ausgewertet wird in index.html (haRechnen).
 * Der Zugang liegt nur hier in der App, ausserhalb der Sicherung in die Google-Cloud, und geht nie an die Weboberflaeche oder ans Display.
 */
@CapacitorPlugin(name = "HomeAssistant")
public class HomeAssistantPlugin extends Plugin {

    private static final String DIENST = "_home-assistant._tcp";
    private final HaVerbindung ha = new HaVerbindung();
    private volatile HaVerbindung.Anmeldung anmeldung;

    private File datei() { return new File(getContext().getNoBackupFilesDir(), "homeassistant.json"); }

    @Override
    public void load() {
        try (FileInputStream in = new FileInputStream(datei())) {
            byte[] b = new byte[(int) Math.min(datei().length(), 16384)];
            int n = 0, r;
            while (n < b.length && (r = in.read(b, n, b.length - n)) > 0) n += r;
            ha.laden(new JSONObject(new String(b, 0, n, StandardCharsets.UTF_8)));
        } catch (Exception ignored) { }                       // noch nie angemeldet
    }

    private void sichern() throws IOException {
        JSONObject o = ha.zugang();
        if (o == null) { datei().delete(); return; }
        File neu = new File(datei().getPath() + ".neu");
        try (FileOutputStream f = new FileOutputStream(neu)) { f.write(o.toString().getBytes(StandardCharsets.UTF_8)); f.getFD().sync(); }
        if (!neu.renameTo(datei())) throw new IOException("Zugang nicht gespeichert");
    }

    private static void fehler(PluginCall call, Exception e) {
        // Kennwort fuer index.html: abgemeldet, zeit, abbruch, netz, zertifikat, fremd
        String k = e instanceof HaVerbindung.Fehler ? ((HaVerbindung.Fehler) e).art
            : e instanceof javax.net.ssl.SSLException ? "zertifikat" : "netz";
        call.reject(e.getMessage() != null ? e.getMessage() : e.toString(), k);
    }

    /** Sucht Home Assistant per mDNS; mit ip: genau dort nachsehen (auch host:port oder eine ganze Adresse). */
    @PluginMethod
    public void finde(PluginCall call) {
        final String ip = call.getString("ip", "");
        final int ms = call.getInt("ms", 4000);
        new Thread(() -> {
            JSArray l = new JSArray();
            List<String> da = new ArrayList<>();
            try {
                if (ip.isEmpty()) for (JSObject o : mdns(ms)) { if (!da.contains(o.optString("ip"))) { da.add(o.optString("ip")); l.put(o); } }
                else { String url = HaVerbindung.suche(ip); if (url != null) { JSObject o = new JSObject(); o.put("ip", java.net.URI.create(url).getHost()); o.put("url", url); l.put(o); } }
            } catch (Exception ignored) { }
            JSObject r = new JSObject();
            r.put("geraete", l);
            call.resolve(r);
        }).start();
    }

    private List<JSObject> mdns(int ms) throws InterruptedException {
        List<JSObject> aus = new ArrayList<>();
        Context ctx = getContext();
        WifiManager wm = (WifiManager) ctx.getApplicationContext().getSystemService(Context.WIFI_SERVICE);
        WifiManager.MulticastLock lock = null;
        if (wm != null) { lock = wm.createMulticastLock("homeassistant"); lock.setReferenceCounted(false); lock.acquire(); }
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
            nsd.discoverServices(DIENST, NsdManager.PROTOCOL_DNS_SD, dl);
            long ende = System.currentTimeMillis() + ms;
            for (long rest; (rest = ende - System.currentTimeMillis()) > 0; ) {
                NsdServiceInfo s = queue.poll(rest, TimeUnit.MILLISECONDS);
                if (s == null) break;
                final CountDownLatch latch = new CountDownLatch(1);
                final NsdServiceInfo[] r = new NsdServiceInfo[1];
                nsd.resolveService(s, new NsdManager.ResolveListener() {
                    @Override public void onResolveFailed(NsdServiceInfo i, int c) { latch.countDown(); }
                    @Override public void onServiceResolved(NsdServiceInfo i) { r[0] = i; latch.countDown(); }
                });
                latch.await(3000, TimeUnit.MILLISECONDS);
                if (r[0] == null) continue;
                InetAddress h = r[0].getHost();
                if (!(h instanceof Inet4Address)) continue;
                String url = HaVerbindung.probiere(h.getHostAddress(), r[0].getPort());
                if (url == null) continue;
                Map<String, byte[]> a = r[0].getAttributes();
                // Mit eigenem Zertifikat passt das nur zum Namen, nicht zur IP: dann die Adresse nehmen, die Home Assistant selbst nennt
                byte[] intern = a == null ? null : a.get("internal_url");
                if (url.startsWith("https") && intern != null) { String x = HaVerbindung.suche(new String(intern, StandardCharsets.UTF_8)); if (x != null) url = x; }
                JSObject o = new JSObject();
                o.put("ip", h.getHostAddress());
                o.put("url", url);
                o.put("name", s.getServiceName());
                byte[] id = a == null ? null : a.get("uuid"), v = a == null ? null : a.get("version");
                if (id != null) o.put("uuid", new String(id, StandardCharsets.UTF_8));
                if (v != null) o.put("version", new String(v, StandardCharsets.UTF_8));
                aus.add(o);
                ende = Math.min(ende, System.currentTimeMillis() + 1200);      // nur noch kurz auf einen zweiten warten
            }
        } finally {
            try { nsd.stopServiceDiscovery(dl); } catch (Exception ignored) { }
            if (lock != null) lock.release();
        }
        return aus;
    }

    /**
     * Oeffnet die Anmeldeseite von Home Assistant im Browser und wartet auf die Rueckkehr. Der Browser springt danach auf
     * http://127.0.0.1:PORT/, das ist ein kleiner Empfaenger in dieser App; das Passwort sieht die App nie.
     */
    @PluginMethod
    public void anmelden(PluginCall call) {
        final String url = call.getString("url", "");
        final String titel = call.getString("titel", "PV-Monitor"), text = call.getString("text", "OK");
        if (url.isEmpty()) { call.reject("url fehlt", "netz"); return; }
        HaVerbindung.Anmeldung alt = anmeldung;
        if (alt != null) alt.abbrechen();
        new Thread(() -> {
            HaVerbindung.Anmeldung a = null;
            try {
                a = new HaVerbindung.Anmeldung(url, titel, text);
                anmeldung = a;
                Intent i = new Intent(Intent.ACTION_VIEW, Uri.parse(a.seite()));
                // „Custom Tab“: Die Seite liegt dann ueber der App statt in einem eigenen Browserfenster, und die App kann sie am Ende schliessen
                Bundle b = new Bundle();
                b.putBinder("android.support.customtabs.extra.SESSION", null);
                i.putExtras(b);
                getActivity().startActivity(i);
                String code = a.warten(5 * 60 * 1000);
                ha.anmelden(url, a.client, code);
                sichern();
                nachVorn();
                call.resolve(new JSObject());
            } catch (android.content.ActivityNotFoundException e) {
                call.reject("kein Browser", "browser");
            } catch (Exception e) {
                if (a != null && a.hatCode()) nachVorn();
                fehler(call, e);
            } finally {
                if (a != null) a.abbrechen();
                if (anmeldung == a) anmeldung = null;
            }
        }).start();
    }

    private void nachVorn() {
        try {
            Intent i = new Intent(getContext(), getActivity().getClass());
            i.addFlags(Intent.FLAG_ACTIVITY_CLEAR_TOP | Intent.FLAG_ACTIVITY_SINGLE_TOP);
            getActivity().startActivity(i);
        } catch (Exception ignored) { }                       // dann steht auf der Seite, dass man zur App zurueck kann
    }

    @PluginMethod
    public void abbrechen(PluginCall call) {
        HaVerbindung.Anmeldung a = anmeldung;
        if (a != null) a.abbrechen();
        call.resolve();
    }

    /** Zugang in Home Assistant loeschen und hier vergessen. */
    @PluginMethod
    public void abmelden(PluginCall call) {
        new Thread(() -> {
            ha.abmelden();
            try { sichern(); } catch (IOException ignored) { }
            call.resolve();
        }).start();
    }

    @PluginMethod
    public void stand(PluginCall call) {
        JSObject r = new JSObject();
        r.put("angemeldet", ha.zugang() != null);
        r.put("url", ha.url());
        call.resolve(r);
    }

    /** Home Assistant hat vom Router eine neue Adresse bekommen: nur uebernehmen, wenn der Zugang dort auch gilt. */
    @PluginMethod
    public void umziehen(PluginCall call) {
        final String url = call.getString("url", "");
        new Thread(() -> {
            try { ha.umziehen(url); sichern(); call.resolve(); } catch (Exception e) { fehler(call, e); }
        }).start();
    }

    /** Einstellungen des Energie-Dashboards und alle Werte, die fuer die Anzeige infrage kommen. */
    @PluginMethod
    public void auswahl(PluginCall call) {
        new Thread(() -> {
            try { call.resolve(JSObject.fromJSONObject(ha.auswahl())); } catch (Exception e) { fehler(call, e); }
        }).start();
    }

    /** Aktuelle Werte der genannten Sensoren; die Verbindung bleibt offen, solange regelmaessig gefragt wird. */
    @PluginMethod
    public void werte(PluginCall call) {
        final List<String> ids = new ArrayList<>();
        JSArray a = call.getArray("ids", new JSArray());
        for (int i = 0; i < a.length() && ids.size() < 40; i++) ids.add(a.optString(i));
        new Thread(() -> {
            try { call.resolve(JSObject.fromJSONObject(ha.werte(ids, 6000))); } catch (Exception e) { fehler(call, e); }
        }).start();
    }

    /** Traegt die Zuordnung in die Textfelder des PV-Monitors in Home Assistant ein. Nur dort, nirgends sonst (siehe HaVerbindung). */
    @PluginMethod
    public void display(PluginCall call) {
        final JSObject felder = call.getObject("felder", new JSObject());
        new Thread(() -> {
            try { JSObject r = new JSObject(); r.put("anzahl", ha.display(felder)); call.resolve(r); } catch (Exception e) { fehler(call, e); }
        }).start();
    }

    @Override
    protected void handleOnDestroy() {
        HaVerbindung.Anmeldung a = anmeldung;
        if (a != null) a.abbrechen();
        ha.schliessen();
    }
}
