# Die eigenen Plugins und Capacitor werden aus JavaScript über ihren Namen gerufen
-keep class de.elektroautonews.balkonstrom.** { *; }
-keep class com.getcapacitor.** { *; }
-keep class org.apache.cordova.** { *; }
-keepattributes *Annotation*, Signature, InnerClasses, EnclosingMethod
-keepclassmembers class * { @android.webkit.JavascriptInterface <methods>; }
# Die USB-Treiber sucht die Bibliothek per Reflexion (ProbeTable), sonst fände das Flashen kein Board
-keep class com.hoho.android.usbserial.** { *; }
# Lesbare Zeilennummern in Absturzberichten
-keepattributes SourceFile, LineNumberTable
