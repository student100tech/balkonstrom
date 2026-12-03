package de.elektroautonews.balkonstrom;

import android.content.Intent;
import com.getcapacitor.Plugin;
import com.getcapacitor.PluginCall;
import com.getcapacitor.PluginMethod;
import com.getcapacitor.annotation.CapacitorPlugin;

/** Play-Fassung: nur Teilen. Selbst-Update ist in Google Play nicht erlaubt,
 *  deshalb fehlt hier downloadAndInstall (siehe android-src/UpdaterPlugin.java). */
@CapacitorPlugin(name = "Updater")
public class UpdaterPlugin extends Plugin {

    /** Oeffnet den Android-Teilen-Dialog mit einem Text (z. B. fuer Telegram). */
    @PluginMethod
    public void shareText(PluginCall call) {
        String text = call.getString("text");
        String title = call.getString("title", "PV-Monitor");
        if (text == null || text.isEmpty()) {
            call.reject("Kein Text zum Teilen");
            return;
        }
        try {
            Intent send = new Intent(Intent.ACTION_SEND);
            send.setType("text/plain");
            send.putExtra(Intent.EXTRA_SUBJECT, title);
            send.putExtra(Intent.EXTRA_TEXT, text);
            Intent chooser = Intent.createChooser(send, title);
            chooser.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            getContext().startActivity(chooser);
            call.resolve();
        } catch (Exception e) {
            call.reject(e.getMessage() != null ? e.getMessage() : e.toString());
        }
    }
}
