// ═════════════════════════════════════════════════════════════════
//  pages_html.h — the welcome page and the owner's settings page
// ═════════════════════════════════════════════════════════════════
//   HELLO_HTML     http://192.168.4.1/hello     pops up by itself when a
//                                               phone joins Sunny's WiFi
//   GO_HTML        http://192.168.4.1/go        after CONNECT is pressed
//   SETTINGS_HTML  http://<sunny-ip>/settings   add Sunny to a home WiFi,
//                                               set an optional owner PIN
//
// In a header for the same reason as dashboard_html.h: the Arduino IDE's
// prototype scanner trips over JavaScript inside an .ino file.
//
// Must sit in the same folder as the .ino file.
#pragma once
#include <Arduino.h>
#include "sunny_logo.h"

// ─────────────────────────────────────────
//  WELCOME PAGE
// ─────────────────────────────────────────
// Deliberately small: the pop-up window phones use for it is a cut-down
// browser. The dashboard works inside it; saving a CSV file may not, which
// is why the page also shows the address to type into a normal browser.
// It works like a public-WiFi sign-in page: CONNECT goes to /go, and that
// is the moment Sunny starts telling an iPhone "you are online" (see
// captiveRedirect() in the sketch).
const char HELLO_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Sunny the Light Reader</title>
    <style>
        *, *::before, *::after { box-sizing: border-box; }
        body { font-family: sans-serif; background: #1a1a1a; color: #e0e0e0; text-align: center; padding: 24px 18px; margin: 0; }
        .logo { display: block; width: 300px; max-width: 100%; margin: 0 auto; mix-blend-mode: screen; }
        .subtitle { color: #e8ff40; font-size: 12px; text-transform: uppercase; letter-spacing: 0.35em; margin: -4px 0 26px; }
        .card { background: #252525; border-radius: 15px; padding: 26px 20px; max-width: 420px; margin: 0 auto; }
        .lead { font-size: 17px; line-height: 1.5; margin: 0 0 22px; }
        .go { display: block; padding: 16px; background: #e8ff40; color: #1a1a1a; border-radius: 10px; text-decoration: none; font-size: 16px; font-weight: 700; letter-spacing: 0.05em; }
        .note { font-size: 12px; color: #888; line-height: 1.6; margin: 20px 0 0; }
        .note b { color: #ccc; font-weight: 600; }
    </style>
</head>
<body>
    <img class="logo" alt="Sunny" src="data:image/jpeg;base64,)rawliteral" SUNNY_LOGO_JPG_B64 R"rawliteral(">
    <div class="subtitle" id="subtitle">the light reader</div>
    <div class="card">
        <p class="lead">You're on Sunny's WiFi.</p>
        <a class="go" href="/go">CONNECT &rarr;</a>
        <p class="note">Your phone may say this WiFi has no internet. That's right: Sunny's WiFi only leads to Sunny.</p>
        <p class="note">Want it in your normal browser, or to save a recording? Stay on Sunny's WiFi and open <b id="addr">192.168.4.1</b></p>
    </div>
    <script>
        // Unit number under the logo ("sunny-3" → "#3"), like the dashboard
        fetch('/light').then(r => r.json()).then(d => {
            const m = String(d.device_id || '').match(/(\d+)\s*$/);
            if (m) document.getElementById('subtitle').textContent = 'the light reader #' + m[1];
        }).catch(() => {});
        document.getElementById('addr').textContent = location.host || '192.168.4.1';
    </script>
</body>
</html>
)rawliteral";

// ─────────────────────────────────────────
//  "CONNECTED" PAGE  (after CONNECT on the welcome page)
// ─────────────────────────────────────────
// By the time this page is on screen, Sunny answers the iPhone's "am I
// online?" with yes. The iPhone asks again when this page has loaded, then
// swaps Cancel for Done at the top of its window. The button waits two
// seconds for that, because only after it can a link leave the pop-up
// window for Safari. The link carries the full address for the same reason.
// If the phone keeps the dashboard inside the window instead (Android
// does), nothing is lost — it works there too.
const char GO_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Sunny the Light Reader</title>
    <style>
        *, *::before, *::after { box-sizing: border-box; }
        body { font-family: sans-serif; background: #1a1a1a; color: #e0e0e0; text-align: center; padding: 40px 18px; margin: 0; }
        .card { background: #252525; border-radius: 15px; padding: 30px 20px; max-width: 420px; margin: 0 auto; }
        .tick { width: 64px; height: 64px; line-height: 64px; border-radius: 50%; background: #e8ff40; color: #1a1a1a; font-size: 34px; font-weight: 700; margin: 0 auto 18px; }
        .lead { font-size: 18px; line-height: 1.5; margin: 0 0 24px; }
        .go { display: block; padding: 16px; background: #e8ff40; color: #1a1a1a; border-radius: 10px; text-decoration: none; font-size: 16px; font-weight: 700; letter-spacing: 0.05em; }
        .go.wait { background: #3a3a3a; color: #888; pointer-events: none; }
        .note { font-size: 12px; color: #888; line-height: 1.6; margin: 20px 0 0; }
        .note b { color: #ccc; font-weight: 600; }
    </style>
</head>
<body>
    <div class="card">
        <div class="tick">&#10003;</div>
        <p class="lead">You're connected to Sunny.</p>
        <a class="go wait" id="go" href="http://192.168.4.1/">ONE MOMENT&hellip;</a>
        <p class="note">If the dashboard doesn't open: tap <b>Done</b> at the top of this window, then open <b id="addr">192.168.4.1</b> in your browser.</p>
    </div>
    <script>
        var host = location.host || '192.168.4.1';
        document.getElementById('addr').textContent = host;
        var go = document.getElementById('go');
        go.href = 'http://' + host + '/';
        setTimeout(function () {
            go.className = 'go';
            go.textContent = 'Open the Dashboard';
        }, 2000);
    </script>
</body>
</html>
)rawliteral";

// ─────────────────────────────────────────
//  SETTINGS PAGE
// ─────────────────────────────────────────
// Open to anyone on Sunny's WiFi unless the owner has set a PIN (there is
// none by default). With a PIN set, every endpoint below checks it on
// Sunny itself; the PIN box on this page is only the front door.
//   POST /owner_check   pin
//   GET  /wifi_status
//   POST /wifi_scan     pin [start=1]
//   POST /wifi_saved    pin
//   POST /wifi_add      pin ssid pass
//   POST /wifi_forget   pin ssid
//   POST /pin_set       pin newpin
const char SETTINGS_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Sunny — Settings</title>
    <style>
        *, *::before, *::after { box-sizing: border-box; }
        body { font-family: sans-serif; background: #1a1a1a; color: #e0e0e0; padding: 20px 16px; margin: 0; }
        .wrap { background: #252525; border-radius: 15px; padding: 22px 18px; max-width: 480px; margin: 0 auto; }
        h1 { color: #e8ff40; font-size: 15px; text-transform: uppercase; letter-spacing: 0.2em; margin: 0 0 4px; text-align: center; }
        h2 { color: #e8ff40; font-size: 12px; text-transform: uppercase; letter-spacing: 0.15em; margin: 26px 0 10px; border-bottom: 1px solid #444; padding-bottom: 8px; }
        p { font-size: 13px; line-height: 1.55; color: #bbb; margin: 8px 0; }
        .muted { color: #888; font-size: 12px; }
        .back { display: inline-block; color: #aaa; font-size: 12px; text-decoration: none; margin-bottom: 14px; }
        input[type=text], input[type=password] { width: 100%; padding: 11px 10px; margin-top: 8px; font-size: 15px; background: #1a1a1a; color: #e8ff40; border: 1px solid #555; border-radius: 8px; }
        input::placeholder { color: #666; }
        button { width: 100%; padding: 12px; margin-top: 10px; font-size: 13px; font-weight: 700; letter-spacing: 0.08em; text-transform: uppercase; background: #e8ff40; color: #1a1a1a; border: 0; border-radius: 8px; cursor: pointer; }
        button.quiet { background: #3a3a3a; color: #e8ff40; }
        button:disabled { opacity: 0.5; cursor: default; }
        .row { display: flex; align-items: center; gap: 10px; background: #333; border-radius: 8px; padding: 10px 12px; margin-top: 6px; font-size: 14px; }
        .row .name { flex: 1; min-width: 0; overflow-wrap: anywhere; }
        .row .tag { font-size: 11px; color: #888; white-space: nowrap; }
        .row .here { color: #88cc66; }
        .row button { width: auto; margin: 0; padding: 6px 10px; font-size: 11px; background: #444; color: #ff8866; }
        .row.pick { cursor: pointer; }
        .row.pick:hover { background: #3a3a3a; }
        .msg { font-size: 13px; line-height: 1.5; min-height: 18px; margin-top: 10px; color: #bbb; overflow-wrap: anywhere; }
        .msg.ok  { color: #88cc66; }
        .msg.err { color: #ff6644; }
        .warn { background: #3a3320; border: 1px solid #665a22; color: #e8d870; border-radius: 8px; padding: 10px 12px; font-size: 12px; line-height: 1.5; margin-top: 12px; }
        label.show { display: block; font-size: 12px; color: #888; margin-top: 8px; }
        .status b { color: #e0e0e0; font-weight: 600; }
        #main, #gate { display: none; }
    </style>
</head>
<body>
<div class="wrap">
    <a class="back" href="/">&larr; back to the dashboard</a>
    <h1>Settings</h1>

    <!-- Front door: only shown when the owner has set a PIN -->
    <div id="gate">
        <p style="text-align:center">This Sunny's owner has set a PIN.<br>Type it to open the settings.</p>
        <input id="gate-pin" type="password" inputmode="numeric" autocomplete="off" maxlength="8" placeholder="Owner PIN" style="text-align:center;letter-spacing:0.3em">
        <button id="gate-btn">Unlock</button>
        <div class="msg err" id="gate-msg"></div>
    </div>

    <div id="main">
        <h2>Where Sunny is</h2>
        <p class="status" id="ap-line"></p>
        <p class="status" id="sta-line"></p>

        <h2>WiFi networks Sunny knows</h2>
        <p class="muted">When one of these is in range, Sunny joins it by itself. Sunny's own WiFi stays on as well.</p>
        <div id="saved"></div>

        <h2>Add a WiFi network</h2>
        <p class="muted">For example your home WiFi. Sunny can use 2.4&nbsp;GHz networks only.</p>
        <button class="quiet" id="scan-btn">Find networks nearby</button>
        <div id="scan-list"></div>
        <input id="ssid" type="text" autocomplete="off" autocapitalize="none" spellcheck="false" maxlength="32" placeholder="Network name">
        <input id="pass" type="password" autocomplete="off" autocapitalize="none" spellcheck="false" maxlength="64" placeholder="Password (empty if it has none)">
        <label class="show"><input type="checkbox" id="showpass"> show the password</label>
        <button id="join-btn">Join this network</button>
        <div class="msg" id="join-msg"></div>

        <h2>Owner PIN (optional)</h2>
        <p class="muted" id="pin-state"></p>
        <input id="newpin" type="password" inputmode="numeric" autocomplete="off" maxlength="8" placeholder="New PIN (4 to 8 digits)">
        <input id="newpin2" type="password" inputmode="numeric" autocomplete="off" maxlength="8" placeholder="New PIN again">
        <button class="quiet" id="pin-btn">Set a PIN</button>
        <button class="quiet" id="pin-off" style="display:none;color:#ff8866">Remove the PIN</button>
        <div class="msg" id="pin-msg"></div>
    </div>
</div>

<script>
    const $ = id => document.getElementById(id);

    // The PIN is remembered until this tab is closed (shared with the dashboard).
    let pin = '';
    try { pin = sessionStorage.getItem('sunnyPin') || ''; } catch (e) {}
    function rememberPin(p) {
        pin = p;
        try {
            if (p) sessionStorage.setItem('sunnyPin', p);
            else   sessionStorage.removeItem('sunnyPin');
        } catch (e) {}
    }

    // Requests carry the PIN when there is one; Sunny checks it each time.
    function post(path, data) {
        const body = new URLSearchParams(Object.assign(pin ? { pin: pin } : {}, data || {}));
        return fetch(path, { method: 'POST', body: body });
    }

    function setMsg(id, text, kind) {
        const el = $(id);
        el.textContent = text || '';
        el.className = 'msg' + (kind ? ' ' + kind : '');
    }

    // ── Front door ──────────────────────────────────────────────
    // Sunny decides: with no PIN set it says "ok" to anyone and the page
    // opens straight away; with a PIN set it refuses until the right one
    // is given, and the PIN box is shown.
    function showPinState(isSet) {
        $('pin-state').textContent = isSet
            ? 'A PIN is set. This page, deleting recordings and calibrating ask for it.'
            : "No PIN is set: anyone on Sunny's WiFi can open this page, delete recordings and calibrate. " +
              'For an exhibition you can set one here.';
        $('pin-btn').textContent = isSet ? 'Change the PIN' : 'Set a PIN';
        $('pin-off').style.display = isSet ? 'block' : 'none';
    }

    function unlock(candidate, quiet) {
        const old = pin;
        pin = candidate;
        return post('/owner_check')
        .then(r => r.text().then(t => {
            if (!r.ok) {
                pin = old;
                rememberPin('');
                $('gate').style.display = 'block';
                if (!quiet) setMsg('gate-msg', t, 'err');
                return;
            }
            rememberPin(candidate);
            let d = {};
            try { d = JSON.parse(t); } catch (e) {}
            $('gate').style.display = 'none';
            $('main').style.display = 'block';
            showPinState(!!d.pin_set);
            refreshStatus();
            loadSaved();
        }))
        .catch(() => { pin = old; $('gate').style.display = 'block'; setMsg('gate-msg', 'No answer from Sunny. Reload this page.', 'err'); });
    }

    $('gate-btn').onclick = () => {
        const v = $('gate-pin').value.trim();
        if (v) unlock(v, false);
    };
    $('gate-pin').onkeydown = e => { if (e.key === 'Enter') $('gate-btn').onclick(); };
    unlock(pin, true);                   // no PIN set, or already typed in this tab → opens at once

    // ── Where Sunny is ──────────────────────────────────────────
    let currentSsid = '';
    function showStatus(d) {
        currentSsid = d.sta ? d.ssid : '';
        $('ap-line').innerHTML = '';
        $('ap-line').append("Sunny's WiFi: ", bold(d.ap), ' — always on, at ', bold(d.ap_ip));
        $('sta-line').innerHTML = '';
        if (d.sta) {
            $('sta-line').append('Also on ', bold(d.ssid), '. From that WiFi, open ',
                                 bold('http://' + d.ip), ' or ', bold('http://' + d.host));
        } else {
            $('sta-line').append('Not on any other WiFi right now.');
        }
    }
    function bold(text) {
        const b = document.createElement('b');
        b.textContent = text;
        return b;
    }
    function refreshStatus() {
        return fetch('/wifi_status?t=' + Date.now()).then(r => r.json())
               .then(d => { showStatus(d); return d; });
    }

    // ── Networks Sunny knows ────────────────────────────────────
    function loadSaved() {
        post('/wifi_saved').then(r => r.json()).then(d => {
            const box = $('saved');
            box.innerHTML = '';
            if (!d.nets.length) {
                const p = document.createElement('p');
                p.className = 'muted';
                p.textContent = 'None yet.';
                box.appendChild(p);
                return;
            }
            d.nets.forEach(n => {
                const row = document.createElement('div');
                row.className = 'row';
                const name = document.createElement('span');
                name.className = 'name';
                name.textContent = n.ssid;
                row.appendChild(name);
                if (n.ssid === currentSsid) {
                    const here = document.createElement('span');
                    here.className = 'tag here';
                    here.textContent = '✓ joined';
                    row.appendChild(here);
                }
                if (n.builtin) {
                    const tag = document.createElement('span');
                    tag.className = 'tag';
                    tag.textContent = 'built in';
                    tag.title = 'Part of the firmware (WIFI_NETWORKS in the sketch)';
                    row.appendChild(tag);
                } else {
                    const b = document.createElement('button');
                    b.textContent = 'Forget';
                    b.onclick = () => forget(n.ssid);
                    row.appendChild(b);
                }
                box.appendChild(row);
            });
        }).catch(() => {});
    }

    function forget(ssid) {
        if (!confirm('Forget “' + ssid + '”? Sunny will stop joining it.')) return;
        post('/wifi_forget', { ssid: ssid })
        .then(r => r.text().then(t => { if (!r.ok) alert(t); }))
        .catch(() => alert('No answer from Sunny.'))
        .finally(() => { setTimeout(() => refreshStatus().then(loadSaved).catch(loadSaved), 800); });
    }

    // ── Find networks nearby ────────────────────────────────────
    function bars(rssi) {
        return rssi >= -60 ? '▂▄▆█' : rssi >= -70 ? '▂▄▆' : rssi >= -80 ? '▂▄' : '▂';
    }

    function renderScan(nets) {
        const box = $('scan-list');
        box.innerHTML = '';
        if (!nets.length) {
            const p = document.createElement('p');
            p.className = 'muted';
            p.textContent = 'No networks found. You can still type the name below.';
            box.appendChild(p);
            return;
        }
        nets.forEach(n => {
            const row = document.createElement('div');
            row.className = 'row pick';
            const name = document.createElement('span');
            name.className = 'name';
            name.textContent = n.ssid;
            const tag = document.createElement('span');
            tag.className = 'tag';
            tag.textContent = (n.lock ? '🔒 ' : '') + bars(n.rssi);
            row.append(name, tag);
            row.onclick = () => {
                $('ssid').value = n.ssid;
                $('pass').value = '';
                $('pass').focus();
            };
            box.appendChild(row);
        });
    }

    function pollScan(tries) {
        post('/wifi_scan').then(r => r.json()).then(d => {
            if (d.scanning && tries < 15) { setTimeout(() => pollScan(tries + 1), 1000); return; }
            renderScan(d.nets);
            $('scan-btn').disabled = false;
            $('scan-btn').textContent = 'Look again';
        }).catch(() => {
            // Looking for networks can knock the phone off Sunny's WiFi for a moment
            if (tries < 15) { setTimeout(() => pollScan(tries + 1), 1000); return; }
            $('scan-btn').disabled = false;
            $('scan-btn').textContent = 'Find networks nearby';
        });
    }

    $('scan-btn').onclick = () => {
        $('scan-btn').disabled = true;
        $('scan-btn').textContent = 'Looking…';
        post('/wifi_scan', { start: 1 }).catch(() => {}).finally(() => setTimeout(() => pollScan(0), 1500));
    };

    $('showpass').onchange = () => { $('pass').type = $('showpass').checked ? 'text' : 'password'; };

    // ── Join a network ──────────────────────────────────────────
    // Sunny answers at once and then tries the network. While it does, its
    // own WiFi may hop to the router's channel, so this phone can lose
    // Sunny for a few seconds — failed polls are simply tried again.
    function pollJoin(started) {
        const again = () => {
            if (Date.now() - started > 45000) {
                setMsg('join-msg', "No answer from Sunny. Check that this phone is still on Sunny's WiFi, then reload this page.", 'err');
                $('join-btn').disabled = false;
                return;
            }
            setTimeout(() => pollJoin(started), 1000);
        };
        fetch('/wifi_status?t=' + Date.now()).then(r => r.json()).then(d => {
            if (d.add === 'ok') {
                showStatus(d);
                setMsg('join-msg', 'Joined “' + d.add_ssid + '” and saved it. From that WiFi, open http://' +
                                   d.ip + ' or http://' + d.host, 'ok');
                $('pass').value = '';
                $('join-btn').disabled = false;
                loadSaved();
            } else if (d.add === 'failed') {
                showStatus(d);
                setMsg('join-msg', d.msg || 'Could not join.', 'err');
                $('join-btn').disabled = false;
            } else {
                again();
            }
        }).catch(again);
    }

    $('join-btn').onclick = () => {
        const ssid = $('ssid').value;
        const pass = $('pass').value;
        if (!ssid) { setMsg('join-msg', 'Type or pick a network name first.', 'err'); return; }
        $('join-btn').disabled = true;
        setMsg('join-msg', 'Sunny is joining “' + ssid + '”… This phone may lose Sunny for a few seconds. Stay on this page.');
        post('/wifi_add', { ssid: ssid, pass: pass })
        .then(r => r.text().then(t => {
            if (!r.ok) { setMsg('join-msg', t, 'err'); $('join-btn').disabled = false; return; }
            setTimeout(() => pollJoin(Date.now()), 1500);
        }))
        .catch(() => { setMsg('join-msg', 'No answer from Sunny.', 'err'); $('join-btn').disabled = false; });
    };

    // ── Set, change or remove the PIN ───────────────────────────
    function sendPin(newpin, doneText) {
        post('/pin_set', { newpin: newpin })
        .then(r => r.text().then(t => {
            if (!r.ok) { setMsg('pin-msg', t, 'err'); return; }
            rememberPin(newpin);
            $('newpin').value = ''; $('newpin2').value = '';
            showPinState(!!newpin);
            setMsg('pin-msg', doneText, 'ok');
        }))
        .catch(() => setMsg('pin-msg', 'No answer from Sunny.', 'err'));
    }

    $('pin-btn').onclick = () => {
        const a = $('newpin').value.trim(), b = $('newpin2').value.trim();
        if (!/^\d{4,8}$/.test(a)) { setMsg('pin-msg', 'A PIN is 4 to 8 digits.', 'err'); return; }
        if (a !== b) { setMsg('pin-msg', 'The two PINs are not the same.', 'err'); return; }
        sendPin(a, 'PIN set. Write it down somewhere safe: a forgotten PIN can only be cleared by re-flashing Sunny.');
    };

    $('pin-off').onclick = () => {
        if (!confirm('Remove the PIN? Anyone on Sunny\'s WiFi can then change settings and delete recordings.')) return;
        sendPin('', 'PIN removed.');
    };
</script>
</body>
</html>
)rawliteral";
