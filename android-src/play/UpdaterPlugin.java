package de.elektroautonews.balkonstrom;

import android.app.Activity;
import android.content.Intent;
import com.getcapacitor.JSObject;
import com.getcapacitor.Plugin;
import com.getcapacitor.PluginCall;
import com.getcapacitor.PluginMethod;
import com.getcapacitor.annotation.CapacitorPlugin;
import com.google.android.play.core.appupdate.AppUpdateManager;
import com.google.android.play.core.appupdate.AppUpdateManagerFactory;
import com.google.android.play.core.appupdate.AppUpdateOptions;
import com.google.android.play.core.install.InstallStateUpdatedListener;
import com.google.android.play.core.install.model.AppUpdateType;
import com.google.android.play.core.install.model.InstallStatus;
import com.google.android.play.core.install.model.UpdateAvailability;

/** Play-Fassung: Teilen und Updates ueber Googles In-App-Update ("flexibel": laedt im
 *  Hintergrund, nichts wird erzwungen). Geladen und installiert wird ausschliesslich
 *  vom Play Store selbst; ein eigenes Herunterladen wie in der Test-App ist dort verboten. */
@CapacitorPlugin(name = "Updater")
public class UpdaterPlugin extends Plugin {

    private AppUpdateManager manager;
    private final InstallStateUpdatedListener horcher = state -> {
        JSObject o = new JSObject();
        switch (state.installStatus()) {
            case InstallStatus.DOWNLOADING:
                long alle = state.totalBytesToDownload();
                o.put("stand", "laedt");
                o.put("prozent", alle > 0 ? (int) (100 * state.bytesDownloaded() / alle) : 0);
                break;
            case InstallStatus.DOWNLOADED: o.put("stand", "geladen"); break;
            case InstallStatus.FAILED: o.put("stand", "fehler"); break;
            case InstallStatus.CANCELED: o.put("stand", "abbruch"); break;
            default: return;
        }
        notifyListeners("storeStand", o);
    };

    @Override
    public void load() {
        manager = AppUpdateManagerFactory.create(getContext());
        manager.registerListener(horcher);
    }

    @Override
    protected void handleOnDestroy() {
        manager.unregisterListener(horcher);
    }

    private static String text(Exception e) {
        return e.getMessage() != null ? e.getMessage() : e.toString();
    }

    /** Fragt den Play Store auf dem Handy: stand = keins | neu | geladen, code = Versionscode (1000 + N). */
    @PluginMethod
    public void storePruefen(PluginCall call) {
        manager.getAppUpdateInfo().addOnSuccessListener(info -> {
            JSObject o = new JSObject();
            o.put("stand", info.installStatus() == InstallStatus.DOWNLOADED ? "geladen"
                    : info.updateAvailability() == UpdateAvailability.UPDATE_AVAILABLE ? "neu" : "keins");
            o.put("code", info.availableVersionCode());
            call.resolve(o);
        }).addOnFailureListener(e -> call.reject(text(e)));
    }

    /** Oeffnet Googles Update-Fenster. ok = der Nutzer hat zugestimmt, der Store laedt jetzt. */
    @PluginMethod
    public void storeLaden(PluginCall call) {
        // Die Auskunft gilt nur fuer einen Versuch, deshalb jedes Mal neu holen
        manager.getAppUpdateInfo().addOnSuccessListener(info -> {
            if (!info.isUpdateTypeAllowed(AppUpdateType.FLEXIBLE)) { call.reject("nicht moeglich"); return; }
            manager.startUpdateFlow(info, getActivity(), AppUpdateOptions.newBuilder(AppUpdateType.FLEXIBLE).build())
                .addOnSuccessListener(r -> {
                    JSObject o = new JSObject();
                    o.put("ok", r == Activity.RESULT_OK);
                    call.resolve(o);
                }).addOnFailureListener(e -> call.reject(text(e)));
        }).addOnFailureListener(e -> call.reject(text(e)));
    }

    /** Geladenes Update einspielen: die App startet dabei neu. */
    @PluginMethod
    public void storeFertig(PluginCall call) {
        manager.completeUpdate().addOnSuccessListener(v -> call.resolve())
            .addOnFailureListener(e -> call.reject(text(e)));
    }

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
