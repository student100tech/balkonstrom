package de.elektroautonews.balkonstrom;
/** Fremd.java am PC gegen fremd_srv.py auf 127.0.0.2 (EcoFlow), .3 (AECC), .4 (Indevolt), .5 (SunEnergyXT). Gibt Zeilen fuer fremdRechnen aus. */
public class FremdProbe {
    static void z(String art, Fremd.Fund f) {
        if (f == null) { System.out.println(art + "\t-"); return; }
        StringBuilder r = new StringBuilder(); for (java.util.Map.Entry<Integer, int[]> e : f.r.entrySet()) r.append(r.length() > 0 ? "," : "").append('"').append(e.getKey()).append("\":").append(java.util.Arrays.toString(e.getValue()));
        System.out.println(art + "\t" + f.name + "\t{" + r + "}\t" + f.text.replace("\n", " "));
    }
    public static void main(String[] a) throws Exception {
        for (int i = 0; i < 2; i++) { z("eco", Fremd.eco("127.0.0.2", 800, 1500, i == 0)); z("ind", Fremd.indevolt("127.0.0.4", 800, 1500, i == 0)); z("sun", Fremd.sun("127.0.0.5", 800, 1500)); }
        for (int i = 0; i < 3; i++) z("aecc", Fremd.aecc("127.0.0.3", 800, 2500));
        System.out.println("fremde Geraete:"); z("aecc", Fremd.aecc("127.0.0.4", 800, 2500)); z("aecc", Fremd.aecc("127.0.0.5", 800, 2500)); z("ind", Fremd.indevolt("127.0.0.5", 800, 2500, true)); z("eco", Fremd.eco("127.0.0.5", 800, 1500, true)); z("sun", Fremd.sun("127.0.0.4", 800, 1500));
        Thread.sleep(27000); z("aecc", Fremd.aecc("127.0.0.3", 800, 2500)); System.exit(0);
    }
}
