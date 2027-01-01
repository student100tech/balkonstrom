package de.elektroautonews.balkonstrom;
import com.sun.net.httpserver.*; import java.net.*; import java.nio.charset.StandardCharsets; import java.util.*; import org.json.*;
public class B { static HaVerbindung ha=new HaVerbindung(); static volatile HaVerbindung.Anmeldung an; static String gespeichert=null;
 public static void main(String[] a) throws Exception { HttpServer s=HttpServer.create(new InetSocketAddress("127.0.0.1",Integer.parseInt(a[0])),0); s.setExecutor(java.util.concurrent.Executors.newCachedThreadPool());
  s.createContext("/",x->{ String r; try { String b=new String(x.getRequestBody().readAllBytes(),StandardCharsets.UTF_8); JSONObject o=b.isEmpty()?new JSONObject():new JSONObject(b); r=tu(x.getRequestURI().getPath().substring(1),o); }
   catch(Throwable e){ String k=e instanceof HaVerbindung.Fehler?((HaVerbindung.Fehler)e).art:e instanceof javax.net.ssl.SSLException?"zertifikat":"netz"; try{ r=new JSONObject().put("fehler",String.valueOf(e.getMessage())).put("code",k).toString(); }catch(JSONException y){r="{}";} }
   byte[] d=r.getBytes(StandardCharsets.UTF_8); x.getResponseHeaders().add("Access-Control-Allow-Origin","*"); x.sendResponseHeaders(200,d.length); x.getResponseBody().write(d); x.close(); }); s.start(); System.out.println("bereit"); }
 static String tu(String m,JSONObject o) throws Exception { switch(m){
  case "suche": { String u=HaVerbindung.suche(o.optString("ip")); return new JSONObject().put("url",u==null?"":u).toString(); }
  case "start": an=new HaVerbindung.Anmeldung(o.optString("url"),"PV-Monitor",o.optString("text")); return new JSONObject().put("seite",an.seite()).put("client",an.client).toString();
  case "warte": { String c=an.warten(o.optInt("ms")>0?o.optInt("ms"):60000); ha.anmelden(o.optString("url"),an.client,c); an.abbrechen(); gespeichert=String.valueOf(ha.zugang()); return "{}"; }
  case "abbrechen": if(an!=null)an.abbrechen(); return "{}"; case "abmelden": ha.abmelden(); return "{}";
  case "stand": return new JSONObject().put("angemeldet",ha.zugang()!=null).put("url",ha.url()).toString();
  case "neustart": { JSONObject z=ha.zugang(); ha.schliessen(); ha=new HaVerbindung(); if(z!=null) ha.laden(new JSONObject(z.toString())); return "{}"; }
  case "umziehen": ha.umziehen(o.optString("url")); return "{}"; case "auswahl": return ha.auswahl().toString(); case "display": return new JSONObject().put("anzahl",ha.display(o.optJSONObject("felder"))).toString();
  case "code": return new JSONObject().put("c",String.valueOf(HaVerbindung.Anmeldung.codeAus(o.optString("z"),o.optString("k")))).toString();
  case "werte": { List<String> l=new ArrayList<>(); JSONArray i=o.optJSONArray("ids"); for(int k=0;k<i.length();k++)l.add(i.optString(k)); return ha.werte(l,6000).toString(); } } throw new Exception("unbekannt "+m); } }
