package org.json; import java.util.*;
public class JSONArray { final List<Object> l=new ArrayList<>(); public JSONArray(){} public JSONArray(String s) throws JSONException { Object o=new P(s).ganz(); if(!(o instanceof JSONArray)) throw new JSONException("kein Array"); l.addAll(((JSONArray)o).l);} 
 public JSONArray put(Object o){l.add(o);return this;} public int length(){return l.size();}
 public JSONObject getJSONObject(int i) throws JSONException { Object o=l.get(i); if(!(o instanceof JSONObject)) throw new JSONException("kein Objekt"); return (JSONObject)o;}
 public JSONObject optJSONObject(int i){ Object o=i<l.size()?l.get(i):null; return o instanceof JSONObject?(JSONObject)o:null;} public String optString(int i){ return i<l.size()?String.valueOf(l.get(i)):"";}
 public String toString(){ StringBuilder b=new StringBuilder("["); for(int i=0;i<l.size();i++){ if(i>0)b.append(','); b.append(P.aus(l.get(i))); } return b.append(']').toString(); } }
