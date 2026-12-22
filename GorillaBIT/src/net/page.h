// Pagina di configurazione servita da BIT. I segnaposto @COSI@ li riempie net.cpp.
#pragma once
static const char PAGE_HEAD[] = R"HTML(<!DOCTYPE html><html lang="it"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Gorilla BIT</title><style>
*{box-sizing:border-box}body{margin:0;background:#0b0816;color:#f3edff;font:17px/1.5 system-ui,sans-serif}main{max-width:520px;margin:0 auto;padding:22px 18px 50px}
.e{display:flex;gap:16px;margin:6px 0 14px}.e i{width:38px;height:50px;border-radius:13px;background:linear-gradient(#cfc6ff 0 12%,#8f7bff 0 74%,#4d4389 0)}
h1{font-size:34px;line-height:1.1;margin:0}h2{font-size:21px;margin:34px 0 4px}p{margin:4px 0 12px;color:#b9aed6}
label{display:block;margin:14px 0 0;font-weight:600}input[type=text],input[type=password],select{width:100%;min-height:48px;margin-top:5px;padding:10px 13px;border:2px solid #3a2c63;border-radius:12px;background:#17102b;color:#fff;font:inherit}
input:focus,select:focus{outline:0;border-color:#ffcc2e}.c{display:flex;align-items:center;gap:10px;font-weight:400}.c input{width:22px;height:22px;accent-color:#8f7bff}
button{width:100%;min-height:54px;margin-top:24px;border:0;border-radius:14px;background:#ffcc2e;color:#2a1a00;font:700 19px system-ui}.b{background:#8f7bff;color:#120a2e}
small{display:block;color:#b9aed6;font-weight:400}.ok{color:#3ddbb0}.no{color:#ff8f7d}progress{width:100%;height:14px;margin-top:14px;accent-color:#8f7bff}
</style></head><body><main><div class="e"><i></i><i></i></div>)HTML";

static const char PAGE_CODE[] = R"HTML(<h1>Che codice vedi?</h1><p>È scritto sullo schermo di BIT, sotto "codice".</p>
<form method="get" action="/"><label>Codice<input type="text" name="k" inputmode="numeric" autocomplete="off" autofocus></label><button>Entra</button></form></main></body></html>)HTML";

static const char PAGE_FORM[] = R"HTML(<h1>Impostazioni di Gorilla BIT</h1><p>I campi vuoti restano come sono.</p>
<form method="post" action="/salva"><input type="hidden" name="k" value="@K@">
<h2>Wi-Fi</h2><p>Solo reti a 2,4 GHz.</p>
<label>Rete<input type="text" name="ssid" maxlength="32" value="@SSID@" list="reti" autocapitalize="off" autocomplete="off"></label><datalist id="reti">@RETI@</datalist>
<label>Password<input type="password" name="pass" maxlength="63" placeholder="@PASS@" autocomplete="off"></label>
<h2>Meteo</h2><label>Città<input type="text" name="city" maxlength="22" value="@CITY@"></label>
<label>Chiave OpenWeather <small class="@CO@">@SO@</small><input type="password" name="ow" maxlength="47" autocomplete="off"></label>
<label class="c"><input type="checkbox" name="owx" value="1">Togli la chiave salvata</label>
<h2>Follower</h2><p>Un token di accesso Instagram per profilo. Lo crei nella dashboard Meta e BIT lo rinnova da solo.</p>
<label>wired.velvet <small class="@C0@">@S0@</small><input type="password" name="t0" maxlength="400" autocomplete="off"></label>
<label>gorillalab <small class="@C1@">@S1@</small><input type="password" name="t1" maxlength="400" autocomplete="off"></label>
<h2>Schermo</h2><label class="c"><input type="checkbox" name="flip" value="1" @FLIP@>Capovolgi l'immagine</label>
<button>Salva</button></form>
<h2>Secondo firmware</h2><p>Carica qui il file .bin di Ambient ASCII. Per passare da uno all'altro: RESET, poi BOOT mentre vedi il logo.</p>
<input type="file" id="f" accept=".bin"><button class="b" id="u" type="button">Carica il firmware</button><progress id="p" max="100" value="0" hidden></progress><p id="m"></p>
<p><small>Dati meteo: <a href="https://open-meteo.com" style="color:inherit">Weather data by Open-Meteo.com</a> (CC BY 4.0) oppure, con la chiave, <a href="https://openweathermap.org/" style="color:inherit">Weather data provided by OpenWeather</a>.</small></p>
<script>
var k="@K@",f=document.getElementById("f"),u=document.getElementById("u"),p=document.getElementById("p"),m=document.getElementById("m");
u.onclick=function(){if(!f.files[0]){m.textContent="Scegli prima il file .bin";return}var x=new XMLHttpRequest,d=new FormData;d.append("bin",f.files[0]);p.hidden=false;u.disabled=true;m.textContent="Non chiudere la pagina.";
x.upload.onprogress=function(e){p.value=e.loaded*100/e.total};x.onload=function(){m.textContent=x.responseText;u.disabled=false};x.onerror=function(){m.textContent="Collegamento interrotto: riprova.";u.disabled=false};x.open("POST","/firmware?k="+k);x.send(d)}
</script></main></body></html>)HTML";

static const char PAGE_SAVED[] = R"HTML(<h1>Salvato</h1><p>BIT si collega adesso. Puoi chiudere questa pagina e guardare lo schermo.</p></main></body></html>)HTML";
