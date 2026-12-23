// SPDX-License-Identifier: GPL-3.0-only
// Momentum-Felucca web flasher: the page (index.html) around flasher.js.
//   1. Web Serial: open Momentum's USB serial port at 134 baud, which restarts a Teensy into its bootloader
//      (the "soft reboot" PJRC's tools use).
//   2. WebHID: the bootloader (HalfKay, 16C0:0478) takes the image. flasher.js plans and sends the reports.
import { TEENSY_VID, HALFKAY_PID, STORE_OFFSET, parseHex, checkImage, planReports, flashReports } from './flasher.js';

const $ = (id) => document.getElementById(id);
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const supported = 'serial' in navigator && 'hid' in navigator;

let latest = null;          // firmware.json's entry
let image = null;           // { name, reports, img }
let busy = false;

function log(s) {
    const t = new Date().toLocaleTimeString();
    $('log').textContent += `[${t}] ${s}\n`;
    $('log').scrollTop = $('log').scrollHeight;
}
function status(s, kind = '') {
    $('status').textContent = s;
    $('status').className = kind;
    if (s)
        log(s);
}
function setCheck(s, ok) {
    $('check').textContent = s;
    $('check').className = 'check ' + (ok === undefined ? '' : ok ? 'ok' : 'bad');
}
function refresh() {
    $('go').disabled = !supported || busy || !image;
    $('connect').disabled = !supported || busy || !image;
}

// ---- the firmware: the latest release (firmware/firmware.json), or a file
function useText(name, text) {
    image = null;
    try {
        const img = parseHex(text);
        const chk = checkImage(img);
        if (!chk.ok) {
            setCheck(chk.message, false);
        } else {
            const reports = planReports(img);
            image = { name, reports, img };
            let s = `${name}: ${(img.top / 1024).toFixed(0)} KB, ready to flash.`;
            if (img.top > STORE_OFFSET)
                s += ' It reaches into the area where Momentum-Felucca keeps its saved data, which will be lost.';
            setCheck(s, true);
            log(`${name}: ${img.bytes} bytes, ${reports.length} blocks`);
        }
    } catch (e) {
        setCheck(`${name}: ${e.message}`, false);
    }
    refresh();
}

async function loadLatest() {
    try {
        const r = await fetch('firmware/firmware.json', { cache: 'no-cache' });
        latest = (await r.json()).latest;
        $('latestName').textContent = `Momentum-Felucca ${latest.version} (latest)`;
        $('latestSub').innerHTML = '';
        const a = document.createElement('a');
        a.href = latest.notes;
        a.textContent = "What's in this release";
        $('latestSub').append(`${latest.file} · `, a);
    } catch (e) {
        $('latestSub').textContent = "Couldn't load the release list. Choose a file from this computer instead.";
        latest = null;
    }
}

async function chooseSource() {
    image = null;
    setCheck('');
    refresh();
    if (document.querySelector('input[name=src]:checked').value === 'latest') {
        if (!latest)
            return;
        setCheck('Downloading…');
        try {
            const r = await fetch('firmware/' + latest.file, { cache: 'no-cache' });
            if (!r.ok)
                throw new Error(`the download failed (${r.status})`);
            useText(latest.file, await r.text());
        } catch (e) {
            setCheck(`Couldn't download the firmware: ${e.message}.`, false);
        }
    } else {
        const f = $('file').files[0];
        if (f)
            useText(f.name, await f.text());
        else
            setCheck('Choose a .hex file.');
    }
}

// ---- the board
async function permittedBootloader() {
    const ds = await navigator.hid.getDevices();
    return ds.find((d) => d.vendorId === TEENSY_VID && d.productId === HALFKAY_PID) || null;
}

async function waitForBootloader(ms) {
    const t0 = Date.now();
    while (Date.now() - t0 < ms) {
        const d = await permittedBootloader();
        if (d)
            return d;
        await sleep(200);
    }
    return null;
}

async function restartIntoBootloader() {
    let port;
    status('Pick Momentum in the list.');
    try {
        port = await navigator.serial.requestPort({ filters: [{ usbVendorId: TEENSY_VID }] });
    } catch (e) {
        if (e.name === 'NotFoundError') {
            status("Nothing was picked. If Momentum wasn't in the list, check the cable. If it's already in bootloader mode, click Connect to the bootloader.");
            return false;
        }
        throw e;
    }
    try {
        await port.open({ baudRate: 134 });   // the restart request
    } catch (e) {
        status(`Couldn't open Momentum's serial port. Close any program using it (a serial monitor, TyCommander) and try again. (${e.message})`, 'bad');
        return false;
    }
    await sleep(300);
    try { await port.close(); } catch (e) { /* it may already have gone */ }
    return true;
}

async function program(dev) {
    const { reports, name } = image;
    if (!dev.opened)
        await dev.open();
    status(`Flashing ${name}…`);
    $('bar').hidden = false;
    $('bar').value = 0;
    const t0 = Date.now();
    await flashReports((r) => dev.sendReport(0, r), reports, (done, total) => {
        $('bar').value = done / total;
    });
    log(`${reports.length} blocks in ${((Date.now() - t0) / 1000).toFixed(1)} s, restart sent`);
    try { await dev.close(); } catch (e) { /* the board has restarted */ }
    status(`Done. Momentum is restarting with ${name}.`, 'ok');
}

async function run(fn) {
    if (busy || !image)
        return;
    busy = true;
    refresh();
    window.onbeforeunload = () => 'Flashing is in progress.';
    try {
        await fn();
    } catch (e) {
        log(`error: ${e.stack || e}`);
        status(`The flash failed: ${e.message} Press Momentum's Boot button, then click Connect to the bootloader to try again.`, 'bad');
    } finally {
        window.onbeforeunload = null;
        busy = false;
        refresh();
    }
}

$('go').addEventListener('click', () => run(async () => {
    let dev = await permittedBootloader();
    if (!dev) {
        if (!(await restartIntoBootloader()))
            return;
        status('Restarting Momentum into its bootloader…');
        dev = await waitForBootloader(6000);    // (found at once if this browser was allowed it before)
        if (!dev) {
            status('Momentum should now be in its bootloader (its screen stops updating). Click Connect to the bootloader and pick the device in the list.');
            return;
        }
    }
    await program(dev);
}));

$('connect').addEventListener('click', () => run(async () => {
    const ds = await navigator.hid.requestDevice({ filters: [{ vendorId: TEENSY_VID, productId: HALFKAY_PID }] });
    if (!ds.length) {
        status("Nothing was picked. If the list was empty, press Momentum's Boot button and try again.");
        return;
    }
    await program(ds[0]);
}));

for (const r of document.querySelectorAll('input[name=src]'))
    r.addEventListener('change', chooseSource);
$('file').addEventListener('change', () => {
    document.querySelector('input[name=src][value=file]').checked = true;
    chooseSource();
});

if (!supported) {
    $('unsupported').style.display = 'block';
}
await loadLatest();
await chooseSource();
