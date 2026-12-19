// ═════════════════════════════════════════════════════════════════
//  dashboard_html.h — the web dashboard served at http://<sunny-ip>/  (V2 hardware)
// ═════════════════════════════════════════════════════════════════
// Lives in its own file because the Arduino IDE scans every .ino to
// auto-generate function prototypes, and that scanner gets confused by a
// large HTML/JavaScript string — it mistakes the JS `function`s for C++
// and the build fails with "'function' does not name a type".
// Header files are not scanned, so the HTML is safe here.
//
// The logo image lives in sunny_logo.h and is stitched in below (C++ joins
// string pieces that sit next to each other).
//
// Must sit in the same folder as the .ino file.
#pragma once
#include <Arduino.h>
#include "sunny_logo.h"

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Sunny the Light Reader</title>
    <style>
        body { font-family: sans-serif; background: #1a1a1a; color: #e0e0e0; text-align: center; padding: 20px; }
        .dashboard-container { background: #252525; padding: 30px; border-radius: 15px; display: inline-block; box-shadow: 0 10px 30px rgba(0,0,0,0.5); min-width: 620px; }
        h2 { color: #e8ff40; font-size: 13px; text-transform: uppercase; letter-spacing: 0.15em; margin: 24px 0 12px; border-bottom: 1px solid #444; padding-bottom: 8px; display: flex; align-items: center; justify-content: center; gap: 8px; }
        h2 .chip { color: #666; font-weight: normal; letter-spacing: 0.05em; font-size: 10px; }   /* the sensor's part number, small */
        .dot { width: 8px; height: 8px; border-radius: 50%; background: #e8ff40; box-shadow: 0 0 6px #e8ff40; display: inline-block; }
        .dot.offline { background: #555; box-shadow: none; }
        .panel { transition: opacity 0.4s; }
        .panel.offline { opacity: 0.35; }
        .bar-container { display: flex; justify-content: center; align-items: flex-end; height: 200px; gap: 8px; margin-top: 20px; border-bottom: 2px solid #444; padding-bottom: 10px; }
        .bar-wrapper { display: flex; flex-direction: column; align-items: center; width: 40px; position: relative; cursor: help; }
        .bar { width: 100%; border-radius: 4px 4px 0 0; transition: height 0.1s ease-out; min-height: 2px; }
        .value { margin-bottom: 5px; font-size: 10px; color: #aaa; }
        .label { margin-top: 10px; font-size: 10px; font-weight: bold; }
        .stat-row { display: flex; justify-content: center; flex-wrap: wrap; gap: 10px; margin-top: 10px; }
        .stat-box { background: #333; padding: 15px; border-radius: 8px; min-width: 110px; position: relative; cursor: help; }
        .stat-label { font-size: 11px; color: #888; text-transform: uppercase; }
        .stat-val { font-size: 22px; font-weight: bold; color: #e8ff40; margin-top: 5px; }
        .stat-unit { font-size: 11px; color: #666; }
        .tooltip { position: absolute; bottom: calc(100% + 10px); left: 50%; transform: translateX(-50%); background: #3a3a3a; color: #e0e0e0; padding: 10px 12px; border-radius: 6px; font-size: 11px; line-height: 1.5; width: 220px; text-align: left; opacity: 0; pointer-events: none; transition: opacity 0.2s; box-shadow: 0 4px 14px rgba(0,0,0,0.6); z-index: 10; text-transform: none; letter-spacing: normal; font-weight: normal; }
        .tooltip::after { content: ''; position: absolute; top: 100%; left: 50%; transform: translateX(-50%); border: 6px solid transparent; border-top-color: #3a3a3a; }
        .tooltip b { color: #e8ff40; font-weight: 600; }
        .stat-box:hover .tooltip,
        .bar-wrapper:hover .tooltip { opacity: 1; }
        .uvi-low    { color: #00ff99; }
        .uvi-mod    { color: #ffff00; }
        .uvi-high   { color: #ff9900; }
        .uvi-vhigh  { color: #ff3300; }
        .uvi-extreme{ color: #cc00ff; }
        .ir-accent  { color: #ff5544; }
        #sensor-status { font-size: 11px; color: #888; margin-top: 6px; }
        .diag { font-size: 11px; color: #666; margin-top: 10px; font-family: monospace; }
        /* Logo — the JPG has a black background; 'screen' blending makes black
           disappear against the dark page, so no transparent version is needed. */
        .logo-wrap { display: inline-block; margin-bottom: 4px; }
        .logo { display: block; width: 400px; max-width: 100%; margin: 0 auto; mix-blend-mode: screen; }
        .subtitle { color: #e8ff40; font-size: 12px; text-transform: uppercase; letter-spacing: 0.35em; margin: -6px 0 22px; }

        /* ── RESPONSIVE ─────────────────────────────────────────────
           Overrides for the fixed desktop sizes above, so the page fits
           phones and tablets instead of rendering zoomed-out. */
        *, *::before, *::after { box-sizing: border-box; }
        .dashboard-container { min-width: 0; width: 100%; max-width: 680px; }
        .bar-container { height: 250px; }            /* JS sizes bars to fit inside */
        .bar-wrapper { flex: 1 1 0; min-width: 0; max-width: 40px; }
        .stat-row { display: grid; grid-template-columns: repeat(4, 1fr); }
        #panel-rec .stat-row { grid-template-columns: 1fr 1fr 1fr 1.6fr; }

        /* Recording controls */
        .rec-btn { cursor: pointer; user-select: none; transition: background 0.2s; }
        .rec-btn:hover { background: #3a3a3a; }
        .rec-btn .stat-label { color: #888; font-weight: 600; }
        .rec-big-dot { width: 34px; height: 34px; border-radius: 50%; background: #555; margin: 10px auto 2px; transition: background 0.2s; }
        .rec-btn.active .stat-label { color: #ff4444; }
        .rec-btn.active .rec-big-dot { background: #ff3333; box-shadow: 0 0 14px #ff3333; animation: recblink 1s steps(1) infinite; }
        .rec-btn.busy { opacity: 0.6; pointer-events: none; }
        .dot.rec-on { animation: recblink 1s steps(1) infinite; }
        @keyframes recblink { 50% { opacity: 0.2; } }
        .rec-select { width: 100%; margin-top: 8px; padding: 6px 4px; background: #222; color: #e8ff40; border: 1px solid #444; border-radius: 6px; font-size: 12px; }
        .rec-actions { display: flex; gap: 6px; margin-top: 8px; }
        .rec-actions a { flex: 1; padding: 7px 4px; background: #3a3a3a; border-radius: 6px; text-decoration: none; font-size: 11px; font-weight: 600; text-align: center; }
        .rec-actions a.disabled { opacity: 0.35; pointer-events: none; }
        .stat-box { min-width: 0; }
        .diag { overflow-wrap: anywhere; }

        /* Touch screens have no hover: tapping a box or bar shows its tooltip */
        .stat-box:focus .tooltip, .bar-wrapper:focus .tooltip { opacity: 1; }
        .stat-box:focus, .bar-wrapper:focus { outline: none; }
        .stat-box a { white-space: nowrap; padding-left: 6px !important; padding-right: 6px !important; }   /* keep button labels on one line */

        /* Keep the outermost bars' tooltips on screen */
        .bar-wrapper:nth-child(-n+2) .tooltip { left: 0; transform: none; }
        .bar-wrapper:nth-child(-n+2) .tooltip::after { left: 14px; }
        .bar-wrapper:nth-child(n+9) .tooltip { left: auto; right: 0; transform: none; }
        .bar-wrapper:nth-child(n+9) .tooltip::after { left: auto; right: 8px; transform: none; }

        /* Link to Settings */
        .settings-link { display: inline-block; margin-top: 22px; padding: 8px 14px; background: #333; color: #aaa; border-radius: 6px; text-decoration: none; font-size: 11px; font-weight: 600; letter-spacing: 0.08em; }
        .settings-link:hover { background: #3a3a3a; color: #e8ff40; }

        /* Owner PIN box (deleting and calibrating ask for it) */
        .modal { display: none; position: fixed; inset: 0; background: rgba(0,0,0,0.7); z-index: 50; align-items: center; justify-content: center; padding: 20px; }
        .modal.show { display: flex; }
        .modal-box { background: #2b2b2b; border: 1px solid #444; border-radius: 12px; padding: 22px 20px; width: 100%; max-width: 300px; }
        .modal-title { color: #e8ff40; font-size: 13px; text-transform: uppercase; letter-spacing: 0.15em; }
        .modal-text { font-size: 12px; color: #aaa; margin: 10px 0 14px; line-height: 1.5; }
        .modal-err { font-size: 12px; color: #ff6644; min-height: 16px; margin-top: 8px; }
        #pin-input { width: 100%; padding: 10px; font-size: 20px; text-align: center; letter-spacing: 0.3em; background: #1a1a1a; color: #e8ff40; border: 1px solid #555; border-radius: 8px; }

        @media (max-width: 600px) {
            body { padding: 16px; }
            .dashboard-container { padding: 18px 14px; border-radius: 12px; }
            .logo { width: 300px; }
            h2 { font-size: 11px; letter-spacing: 0.1em; }
            .stat-row,
            #panel-rec .stat-row { grid-template-columns: repeat(2, 1fr); }
            #panel-rec .stat-box:last-child { grid-column: 1 / -1; }   /* buttons full width */
            .stat-box { padding: 12px 8px; }
            .stat-val { font-size: 20px; }
            .bar-container { height: 210px; gap: 4px; }
            .value, .label { font-size: 9px; }
            .tooltip { width: 180px; }
        }
    </style>
</head>
<body>
    <div class="logo-wrap">
      <img id="logo-smooth" class="logo" alt="Sunny" src="data:image/jpeg;base64,)rawliteral" SUNNY_LOGO_JPG_B64 R"rawliteral(">
    </div>
    <div class="subtitle" id="subtitle">the light reader</div>
    <div class="dashboard-container">
        <div id="status">📡 Connecting...</div>
        <div id="sensor-status"></div>

        <div class="panel" id="panel-as7341">
          <h2 title="AS7341 10-channel spectral sensor"><span class="dot" id="dot-as7341"></span>Colour spectrum <span class="chip">AS7341</span></h2>
          <div class="bar-container" id="chart"></div>
        </div>

        <div class="panel" id="panel-tsl">
          <h2 title="TSL2591 visible + infrared light sensor"><span class="dot" id="dot-tsl"></span>Brightness <span class="chip">TSL2591</span></h2>
          <div class="stat-row">
            <div class="stat-box" tabindex="0">
              <div class="stat-label">Lux</div>
              <div class="stat-val" id="t-lux">--</div>
              <div class="stat-unit">lx</div>
              <div class="tooltip"><b>Calibrated brightness</b> in lux — light as the human eye perceives it. Computed from both diodes using the vendor's formula, weighted to match the eye's peak sensitivity near 555&nbsp;nm. Range ~188&nbsp;&micro;lx to 88,000&nbsp;lx.</div>
            </div>
            <div class="stat-box" tabindex="0">
              <div class="stat-label">Infrared</div>
              <div class="stat-val ir-accent" id="t-ir">--</div>
              <div class="stat-unit">counts (IR)</div>
              <div class="tooltip"><b>IR-only photodiode</b> (~700&ndash;1100&nbsp;nm). Detects invisible near-infrared light. Strong in sunlight and incandescent bulbs, near-zero in pure LED light.</div>
            </div>
            <div class="stat-box" tabindex="0">
              <div class="stat-label">Full Spectrum</div>
              <div class="stat-val" id="t-full">--</div>
              <div class="stat-unit">counts</div>
              <div class="tooltip"><b>Wideband photodiode</b> (~300&ndash;1100&nbsp;nm). Sees visible light AND infrared at the same time &mdash; no filter applied.</div>
            </div>
            <div class="stat-box" tabindex="0">
              <div class="stat-label">Visible</div>
              <div class="stat-val" id="t-vis">--</div>
              <div class="stat-unit">full &minus; IR</div>
              <div class="tooltip"><b>Computed: Full &minus; IR.</b> Estimates the visible portion of light by subtracting the IR contribution from the wideband reading. The sensor has no visible-only diode &mdash; this is a derived value.</div>
            </div>
          </div>
        </div>

        <div class="panel" id="panel-veml">
          <h2 title="VEML6075 UV-A / UV-B sensor"><span class="dot" id="dot-veml"></span>Ultraviolet <span class="chip">VEML6075</span></h2>
          <div class="stat-row">
            <div class="stat-box" tabindex="0">
              <div class="stat-label">UV-A</div>
              <div class="stat-val" id="v-uva">--</div>
              <div class="stat-unit">counts</div>
              <div class="tooltip"><b>Compensated UV-A</b> (~365&nbsp;nm), clamped at zero. The CSV logs the same value.</div>
            </div>
            <div class="stat-box" tabindex="0">
              <div class="stat-label">UV-B</div>
              <div class="stat-val" id="v-uvb">--</div>
              <div class="stat-unit">counts</div>
              <div class="tooltip"><b>Compensated UV-B</b> (~330&nbsp;nm). Expect a flat zero indoors and behind window glass &mdash; ordinary glass blocks essentially all UV-B. That is correct physics, not a fault.</div>
            </div>
            <div class="stat-box" tabindex="0">
              <div class="stat-label">UV Index</div>
              <div class="stat-val" id="v-uvi">--</div>
              <div class="stat-unit">UVI</div>
              <div class="tooltip"><b>Derived from the clamped UV-A and UV-B</b> using the vendor's responsivity constants. Only meaningful outdoors in direct sun.</div>
            </div>
            <div class="stat-box" style="display:flex;flex-direction:column;justify-content:center;gap:6px">
              <a href="#" id="veml-cal-btn" onclick="vemlCalibrate();return false" style="padding:8px 12px;background:#3a3a3a;color:#e8ff40;border-radius:6px;text-decoration:none;font-size:11px;font-weight:600" title="Dark calibration: cover the sensor first">&#9678; CALIBRATE</a>
              <a href="/veml_debug" target="_blank" style="padding:8px 12px;background:#3a3a3a;color:#88aacc;border-radius:6px;text-decoration:none;font-size:11px;font-weight:600">&#9636; RAW REGISTERS</a>
            </div>
          </div>
          <div class="diag" id="veml-diag">signed: -- / --&nbsp;&nbsp;raw: -- / --&nbsp;&nbsp;comp: -- / --</div>
          <div style="font-size:11px;color:#666;margin-top:4px">Dashboard and CSV show the same clamped values. The diagnostic line above shows the unclamped working value.</div>
        </div>

        <div class="panel" id="panel-rec">
          <h2><span class="dot" id="dot-rec" style="background:#555;box-shadow:none"></span>Recording</h2>
          <div class="stat-row">
            <div class="stat-box rec-btn" id="rec-btn" role="button" tabindex="0" onclick="recToggle()" onkeydown="if(event.key==='Enter'||event.key===' '){event.preventDefault();recToggle();}">
              <div class="stat-label" id="rec-btn-label">Record</div>
              <div class="rec-big-dot"></div>
            </div>
            <div class="stat-box" tabindex="0">
              <div class="stat-label">Status</div>
              <div class="stat-val" id="rec-status" style="color:#888">IDLE</div>
              <div class="stat-unit" id="rec-rows">0 rows</div>
              <div class="stat-unit" id="rec-store">--</div>
            </div>
            <div class="stat-box">
              <div class="stat-label">Interval</div>
              <div class="stat-unit" style="margin-top:6px">one row every</div>
              <select class="rec-select" id="rec-interval" onchange="setRecInterval(this.value)">
                <option value="200">200 ms</option>
                <option value="500">500 ms</option>
                <option value="1000">1 s</option>
                <option value="5000">5 s</option>
                <option value="10000">10 s</option>
                <option value="60000">1 min</option>
              </select>
            </div>
            <div class="stat-box">
              <div class="stat-label">Files</div>
              <select class="rec-select" id="rec-file"><option>loading…</option></select>
              <div class="rec-actions">
                <a href="#" id="rec-dl"  style="color:#e8ff40" onclick="downloadRec();return false">⬇ DOWNLOAD</a>
                <a href="#" id="rec-del" style="color:#ff6644" onclick="deleteRec();return false">🗑 DELETE</a>
              </div>
            </div>
          </div>
          <div style="font-size:11px;color:#666;margin-top:10px">Press RECORD to start, press it again to stop. On Sunny itself: press the left button (“rec”), then the right button (“yes”). Each recording is its own file, named by the date and time it started. Saved to the microSD card if one is inserted, otherwise to internal flash.</div>
          <div style="font-size:11px;color:#666;margin-top:4px" id="time-sync-note">⏱ Time sync: checking…</div>
        </div>

        <a class="settings-link" href="/settings">&#9881; SETTINGS &middot; add Sunny to your WiFi</a>
    </div>

    <!-- Owner PIN box — only ever shown if the owner has set a PIN in
         Settings (there is none by default). A page-made box instead of the browser's prompt(),
         because the pop-up window phones show after joining Sunny's WiFi
         doesn't always allow browser prompts. -->
    <div class="modal" id="pin-modal">
      <div class="modal-box">
        <div class="modal-title">Owner PIN</div>
        <div class="modal-text" id="pin-why"></div>
        <input id="pin-input" type="password" inputmode="numeric" autocomplete="off" maxlength="8">
        <div class="modal-err" id="pin-err"></div>
        <div class="rec-actions">
          <a href="#" id="pin-cancel" style="color:#aaa">CANCEL</a>
          <a href="#" id="pin-ok" style="color:#e8ff40">OK</a>
        </div>
      </div>
    </div>

    <script>
        // Push this browser's clock to Sunny. Sunny ignores it if NTP has
        // already synced; otherwise this is what gives correct timestamps
        // on Sunny's WiFi (no internet = no NTP).
        fetch('/settime?epoch=' + Math.floor(Date.now() / 1000)).catch(() => {});

        const config = [
            { ch: 'F1',    c: '#7000FF', nm: '415 nm',          desc: 'Violet — near the UV edge of human vision' },
            { ch: 'F2',    c: '#0033FF', nm: '445 nm',          desc: 'Indigo / deep blue' },
            { ch: 'F3',    c: '#0099FF', nm: '480 nm',          desc: 'Blue' },
            { ch: 'F4',    c: '#00FFCC', nm: '515 nm',          desc: 'Cyan / blue-green' },
            { ch: 'F5',    c: '#33FF00', nm: '555 nm',          desc: 'Green — peak human-eye sensitivity (photopic)' },
            { ch: 'F6',    c: '#FFCC00', nm: '590 nm',          desc: 'Yellow / amber' },
            { ch: 'F7',    c: '#FF6600', nm: '630 nm',          desc: 'Orange / red' },
            { ch: 'F8',    c: '#FF0000', nm: '680 nm',          desc: 'Deep red — near the IR edge of vision' },
            { ch: 'Clear', c: '#CCCCCC', nm: '~350–1000 nm',    desc: 'Wideband, no filter — visible + some NIR. Roughly comparable to "Full Spectrum" under Brightness.' },
            { ch: 'NIR',   c: '#660000', nm: '~910 nm',         desc: 'Near-infrared, narrow band (~50 nm wide). Invisible to the eye.' }
        ];

        function uviClass(v) {
            if (v < 3)  return 'uvi-low';
            if (v < 6)  return 'uvi-mod';
            if (v < 8)  return 'uvi-high';
            if (v < 11) return 'uvi-vhigh';
            return 'uvi-extreme';
        }

        function setOnline(id, online) {
            document.getElementById('panel-' + id).classList.toggle('offline', !online);
            document.getElementById('dot-'   + id).classList.toggle('offline', !online);
        }

        // Format lux for display (TSL2591 can return up to ~88,000 lux,
        // or saturation sentinel values that are very large / negative).
        function fmtLux(v) {
            if (!isFinite(v) || v < 0 || v > 90000) return 'SAT';
            if (v >= 1000) return v.toFixed(0);
            if (v >= 10)   return v.toFixed(1);
            return v.toFixed(2);
        }

        setInterval(() => {
            fetch('/light?t=' + Date.now())
            .then(r => r.json())
            .then(data => {
                document.getElementById('status').textContent = '📡 Live';

                // Unit number from DEVICE_ID ("sunny-3" → "#3"), shown under
                // the logo and in the browser tab. Falls back to the full ID
                // if it has no number in it.
                if (data.device_id && !window.unitShown) {
                    const m = String(data.device_id).match(/(\d+)\s*$/);
                    const tag = m ? '#' + m[1] : data.device_id;
                    document.getElementById('subtitle').textContent = 'the light reader ' + tag;
                    document.title = 'Sunny the Light Reader ' + tag;
                    window.unitShown = true;
                }

                setOnline('as7341', data.as7341_ok);
                setOnline('tsl',    data.tsl2591_ok);
                setOnline('veml',   data.veml_ok);

                let s = '';
                if (!data.as7341_ok)  s += '⚠ Colour sensor offline (AS7341)  ';
                if (!data.tsl2591_ok) s += '⚠ Brightness sensor offline (TSL2591)  ';
                if (!data.veml_ok)    s += '⚠ UV sensor offline (VEML6075)';
                document.getElementById('sensor-status').textContent = s;

                if (data.as7341_ok) {
                    // Bars are built ONCE, then only their height and number are
                    // updated. Rebuilding them every poll replaced the element
                    // under the mouse, which made its tooltip blink.
                    const chart = document.getElementById('chart');
                    if (!chart.children.length) {
                        let html = '';
                        config.forEach(item => {
                            html += `<div class="bar-wrapper" tabindex="0"><div class="value">0</div><div class="bar" style="height:0px;background:${item.c};box-shadow:0 0 8px ${item.c}44;"></div><div class="label">${item.ch}</div><div class="tooltip"><b>${item.nm}</b><br>${item.desc}</div></div>`;
                        });
                        chart.innerHTML = html;
                    }
                    let maxVal = Math.max(...config.map(i => data[i.ch] || 0), 200);
                    // Tallest bar fills the chart minus room for its number and label
                    const maxH = chart.clientHeight - 70;
                    config.forEach((item, idx) => {
                        let v = data[item.ch] || 0;
                        const w = chart.children[idx];
                        w.querySelector('.value').textContent = v;
                        w.querySelector('.bar').style.height = ((v / maxVal) * maxH) + 'px';
                    });
                }

                document.getElementById('t-lux').textContent  = fmtLux(parseFloat(data.t_lux));
                document.getElementById('t-ir').textContent   = data.t_ir;
                document.getElementById('t-full').textContent = data.t_full;
                document.getElementById('t-vis').textContent  = data.t_vis;

                document.getElementById('v-uva').textContent = Math.round(data.v_uva);
                document.getElementById('v-uvb').textContent = Math.round(data.v_uvb);
                let vuviEl = document.getElementById('v-uvi');
                vuviEl.textContent = data.v_uvi;
                vuviEl.className = 'stat-val ' + uviClass(parseFloat(data.v_uvi));

                updateCalBtn(data.v_cal, data.v_cal_left, data.v_cal_at);

                // Diagnostic line: unclamped working value vs raw registers.
                document.getElementById('veml-diag').textContent =
                    'signed A/B: ' + parseFloat(data.v_uva_signed).toFixed(1) +
                    ' / ' + parseFloat(data.v_uvb_signed).toFixed(1) +
                    '   raw A/B: ' + data.v_raw_uva + ' / ' + data.v_raw_uvb +
                    '   comp1/comp2: ' + data.v_comp1 + ' / ' + data.v_comp2;

                // Recording status (also catches recordings started with the button)
                if (data.recording !== recOn) { recOn = data.recording; refreshFiles(); }
                updateRecUi(data.rec_rows || 0);

                pinNeeded = !!data.pin_set;

                // Show Sunny's own clock so you can verify it at a glance
                const tsNote = document.getElementById('time-sync-note');
                if (data.time_synced) {
                    tsNote.textContent = '⏱ ' + data.device_time + ' (via ' + data.time_source + ')';
                    tsNote.style.color = '#88aa66';
                } else {
                    tsNote.textContent = '⏱ Time sync: not yet — CSV will use session time';
                    tsNote.style.color = '#aa6644';
                }
            })
            .catch(() => {
                document.getElementById('status').textContent = '⚠ Connection lost';
            });
        }, 250);

        // ── Owner PIN ─────────────────────────────────────────────
        // Optional. A new Sunny has no PIN and nothing here ever asks for
        // one. If the owner set a PIN in Settings, deleting a recording
        // and calibrating ask for it. It is remembered until this tab is
        // closed (the Settings page shares it), so it is typed once.
        let pinNeeded = false;               // from /light: has the owner set a PIN?
        let ownerPin = '';
        try { ownerPin = sessionStorage.getItem('sunnyPin') || ''; } catch (e) {}

        function rememberPin(p) {
            ownerPin = p;
            try {
                if (p) sessionStorage.setItem('sunnyPin', p);
                else   sessionStorage.removeItem('sunnyPin');
            } catch (e) {}
        }

        // Resolves with the PIN ('' when none is set), or null if the box
        // was cancelled.
        function askPin(why, err) {
            if (!err && (ownerPin || !pinNeeded)) return Promise.resolve(ownerPin);
            return new Promise(resolve => {
                const modal = document.getElementById('pin-modal');
                const input = document.getElementById('pin-input');
                document.getElementById('pin-why').textContent = why;
                document.getElementById('pin-err').textContent = err || '';
                input.value = '';
                modal.classList.add('show');
                input.focus();
                const done = v => {
                    modal.classList.remove('show');
                    input.onkeydown = null;
                    resolve(v);
                };
                document.getElementById('pin-ok').onclick = () => { done(input.value.trim() || null); return false; };
                document.getElementById('pin-cancel').onclick = () => { done(null); return false; };
                input.onkeydown = e => {
                    if (e.key === 'Enter')  done(input.value.trim() || null);
                    if (e.key === 'Escape') done(null);
                };
            });
        }

        // A request only the owner may make. Asks for the PIN when needed,
        // and asks again if Sunny says it was wrong. Resolves with
        // { ok, text }, or null if the PIN box was cancelled.
        function ownerGet(url, why, err) {
            return askPin(why, err).then(pin => {
                if (pin === null) return null;
                const sep = url.indexOf('?') < 0 ? '?' : '&';
                return fetch(pin ? url + sep + 'pin=' + encodeURIComponent(pin) : url)
                .then(r => r.text().then(t => {
                    if (r.status === 403 || r.status === 429) {
                        rememberPin('');
                        return ownerGet(url, why, t);
                    }
                    rememberPin(pin);
                    return { ok: r.ok, text: t };
                }));
            });
        }

        // ── UV calibration button ─────────────────────────────────
        // CALIBRATE → CALIBRATING… n → ✓ CALIBRATED (saved on Sunny, kept
        // after power-off). Clicking CALIBRATED runs it again.
        let calState = '';
        function updateCalBtn(state, left, when) {
            const b = document.getElementById('veml-cal-btn');
            if (!b || !state) return;
            const key = state + left + when;
            if (key === calState) return;
            calState = key;
            if (state === 'running') {
                b.innerHTML = '&#9678; CALIBRATING… ' + left;
                b.style.color = '#888';
                b.style.pointerEvents = 'none';
                b.title = 'Keep the sensor covered';
            } else if (state === 'done') {
                b.innerHTML = '&#10003; CALIBRATED';
                b.style.color = '#88cc66';
                b.style.pointerEvents = '';
                b.title = (when ? 'Calibrated ' + when + '. ' : '') + 'Saved on Sunny. Click to calibrate again.';
            } else {
                b.innerHTML = '&#9678; CALIBRATE';
                b.style.color = '#e8ff40';
                b.style.pointerEvents = '';
                b.title = 'Dark calibration: cover the sensor first';
            }
        }

        function vemlCalibrate() {
            const again = calState.startsWith('done');
            // PIN first (if one is set), so the sensor only needs covering once it's typed.
            askPin('Calibrating the UV sensor needs the owner PIN.').then(pin => {
                if (pin === null) return;
                rememberPin(pin);                    // ownerGet() below checks it and asks again if wrong
                const msg = (again ? 'Calibrate again?\n\n' : '') +
                    'Cover the sensor completely, then press OK and keep it covered for about 10 seconds.';
                if (!confirm(msg)) return;
                ownerGet('/veml_zero', 'Calibrating the UV sensor needs the owner PIN.')
                .then(res => {
                    if (!res) return;
                    if (!res.ok) { alert(res.text); return; }
                    updateCalBtn('running', 8, '');      // the live poll takes over from here
                })
                .catch(() => alert('Request failed'));
            });
        }

        // ── Recording controls ─────────────────────────────────────
        let recOn = false;
        let recBusy = false;
        let filesSig = '';

        function updateRecUi(rows) {
            const btn = document.getElementById('rec-btn');
            const dot = document.getElementById('dot-rec');
            const st  = document.getElementById('rec-status');
            btn.classList.toggle('active', recOn);
            dot.classList.toggle('rec-on', recOn);
            dot.style.background = recOn ? '#ff4444' : '#555';
            dot.style.boxShadow  = recOn ? '0 0 8px #ff4444' : 'none';
            st.textContent = recOn ? 'REC' : 'IDLE';
            st.style.color = recOn ? '#ff4444' : '#888';
            if (rows !== undefined) document.getElementById('rec-rows').textContent = rows + ' rows';
        }

        function recToggle() {
            if (recBusy) return;
            recBusy = true;
            const btn = document.getElementById('rec-btn');
            btn.classList.add('busy');
            fetch('/rec?action=' + (recOn ? 'stop' : 'start'))
            .then(r => r.json().then(d => ({ ok: r.ok, d })))
            .then(({ ok, d }) => {
                recOn = d.recording;
                updateRecUi(d.rows);
                if (!ok) alert('Could not start recording — no microSD card and no internal storage?');
                refreshFiles();
            })
            .catch(() => alert('Request failed'))
            .finally(() => { recBusy = false; btn.classList.remove('busy'); });
        }

        function setRecInterval(ms) {
            fetch('/rec_interval?ms=' + ms).catch(() => alert('Could not change the interval'));
        }

        // "rec_2026-11-25_14-32-05.csv" → "2026-11-25 14:32:05"
        function prettyName(n) {
            let m = n.match(/^rec_(\d{4}-\d{2}-\d{2})_(\d{2})-(\d{2})-(\d{2})(_\d+)?\.csv$/);
            if (m) return m[1] + ' ' + m[2] + ':' + m[3] + ':' + m[4] + (m[5] || '');
            m = n.match(/^rec_nosync_(\d+)\.csv$/);
            if (m) return 'no clock #' + m[1];
            return n;
        }

        function fmtSize(b) {
            return b >= 1048576 ? (b / 1048576).toFixed(1) + ' MB' : (b / 1024).toFixed(1) + ' KB';
        }

        function refreshFiles() {
            fetch('/files?t=' + Date.now())
            .then(r => r.json())
            .then(d => {
                const sel = document.getElementById('rec-file');
                const sig = JSON.stringify(d);
                // Don't rebuild while the list is open, and only when it changed
                if (sig === filesSig || document.activeElement === sel) return;
                filesSig = sig;
                const keep = sel.value;
                sel.innerHTML = '';
                d.files.forEach(f => {
                    const o = document.createElement('option');
                    o.value = f.name;
                    o.textContent = prettyName(f.name) + ' · ' + fmtSize(f.bytes) + (f.name === d.current ? '  ● REC' : '');
                    sel.appendChild(o);
                });
                if (!d.files.length) {
                    const o = document.createElement('option');
                    o.textContent = 'no recordings yet';
                    o.value = '';
                    sel.appendChild(o);
                } else if (d.files.some(f => f.name === keep)) {
                    sel.value = keep;                 // keep the user's pick
                }                                     // otherwise the newest (first) is selected
                const none = !d.files.length;
                document.getElementById('rec-dl').classList.toggle('disabled', none);
                document.getElementById('rec-del').classList.toggle('disabled', none);
            })
            .catch(() => {});
        }

        function downloadRec() {
            const name = document.getElementById('rec-file').value;
            if (!name) return;
            const a = document.createElement('a');
            a.href = '/recording.csv?file=' + encodeURIComponent(name);
            a.download = '';
            document.body.appendChild(a); a.click(); a.remove();
        }

        function deleteRec() {
            const name = document.getElementById('rec-file').value;
            if (!name) return;
            if (!confirm('Delete the recording ' + prettyName(name) + '? This cannot be undone.')) return;
            ownerGet('/recording.csv?clear=1&file=' + encodeURIComponent(name),
                     'Deleting a recording needs the owner PIN.')
            .then(res => {
                if (!res) return;                     // PIN box cancelled
                if (!res.ok) alert(res.text);
                filesSig = '';
                refreshFiles();
            })
            .catch(() => alert('Request failed'));
        }

        // Every 2 s: current file size, storage and interval
        setInterval(() => {
            fetch('/recording_status?t=' + Date.now())
            .then(r => r.json())
            .then(d => {
                const where = d.storage === 'SD' ? 'microSD' : d.storage === 'flash' ? 'internal flash' : 'no storage';
                document.getElementById('rec-store').textContent =
                    (d.recording ? fmtSize(d.file_bytes) + ' · ' : '') + where;
                const iv = document.getElementById('rec-interval');
                if (document.activeElement !== iv) iv.value = String(d.interval_ms);
            })
            .catch(() => {});
        }, 2000);

        // Every 5 s: the file list (sizes grow while recording)
        refreshFiles();
        setInterval(refreshFiles, 5000);
    </script>
</body>
</html>
)rawliteral";
