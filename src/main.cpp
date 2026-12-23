// SPDX-License-Identifier: GPL-3.0-only
// Momentum-Felucca: Momentum's hardware around the Felucca core and its Momentum UI (felucca_core.c).
//   display   ILI9341 320x240 over SPI DMA, one uncached frame buffer in RAM2 (as Momentum's DisplayStyle.h)
//   controls  four push encoders (EncoderTool), ten buttons and eight red/green LEDs on shift registers
//   storage   Felucca's 1 MiB NOR in the top of the program flash
//   MIDI      USB device, USB host and TRS (Serial1) in and out
//   audio     the core renders 64 frames an update into the I2S output and USB audio
#include <Arduino.h>
#include <Audio.h>
#include <USBHost_t36.h>
#include <ILI9341_t3n.h>
#define HELD 2
#define HELD_REPEAT 3
#include "EncoderTool/EncoderTool.h"
#include "felucca_api.h"
using namespace EncoderTool;

// ------------------------------------------------------------------ pins ---
static constexpr unsigned srA = 40, srB = 41, srC = 42, pinLD = 45, pinCLK = 6;   // the input shift registers
static constexpr unsigned latchPin = 26, clockPin = 9, dataPinG = 44, dataPinR = 43;   // the LED shift registers
static constexpr unsigned TFT_CS = 10, TFT_DC = 5, TFT_RST = 4, TFT_MOSI = 11, TFT_SCLK = 13, TFT_MISO = 255;

// ------------------------------------------------------------- core hooks ---
extern "C" uint32_t port_cycles(void) { return ARM_DWT_CYCCNT; }
extern "C" uint32_t port_irq_save(void)          // the audio update (the software interrupt) held off
{
    uint32_t was = NVIC_IS_ENABLED(IRQ_SOFTWARE);
    NVIC_DISABLE_IRQ(IRQ_SOFTWARE);
    return was;
}
extern "C" void port_irq_restore(uint32_t f)
{
    if (f)
        NVIC_ENABLE_IRQ(IRQ_SOFTWARE);
}

// ---------------------------------------------- the NOR in program flash ---
// Felucca stores its settings, projects and user presets in 4 KiB sectors of a NOR flash (storage.c): erased to
// 0xFF, programmed by clearing bits. The MicroMod's 16 MiB QSPI flash is that kind of part: 1 MiB of it just under
// the EEPROM emulation (0x60FC0000) holds them, so they need no SD card and survive uploads of a smaller program.
// Reads come straight from the mapped flash; an erase or a program runs with the interrupts off (the core's
// eepromemu_* routines, in ITCM) and an erase is preceded by two silent audio updates, as on the FM-1, where the DMA
// would otherwise loop a stale buffer for the 20-50 ms of the erase.
extern "C" void eepromemu_flash_write(void *addr, const void *data, uint32_t len);
extern "C" void eepromemu_flash_erase_sector(void *addr);
extern "C" unsigned long _flashimagelen;
static constexpr uint32_t NOR_SIZE = 0x100000, NOR_BASE = 0x60FC0000 - NOR_SIZE;
static bool norOk;
static volatile uint8_t audioHush;               // 1 asked, counts the silent updates since
static bool norOpen() { return 0x60000000u + (uint32_t)&_flashimagelen <= NOR_BASE; }   // (the program not grown into it)
extern "C" int port_nor_ok(void) { return norOk; }
extern "C" int port_nor_read(uint32_t off, void *dst, uint32_t n)
{
    if (!norOk || off + n > NOR_SIZE)
        return -1;
    memcpy(dst, (const void *)(NOR_BASE + off), n);
    return 0;
}
extern "C" int port_nor_erase(uint32_t off)
{
    if (!norOk || off + 4096u > NOR_SIZE)
        return -8;
    audioHush = 1;
    for (uint32_t t = millis(); audioHush < 3 && millis() - t < 20;)
        ;
    eepromemu_flash_erase_sector((void *)(NOR_BASE + (off & ~4095u)));
    audioHush = 0;
    const uint32_t *w = (const uint32_t *)(NOR_BASE + (off & ~4095u));
    for (int i = 0; i < 1024; i++)
        if (w[i] != 0xFFFFFFFFu)
            return -8;
    return 0;
}
extern "C" int port_nor_prog(uint32_t off, const void *src, uint32_t n)
{
    static uint8_t b[256];                       // (a RAM source, one page at a time)
    const uint8_t *s = (const uint8_t *)src;
    if (!norOk || off + n > NOR_SIZE)
        return -8;
    while (n) {
        uint32_t k = 256u - (off & 255u);        // a page program wraps inside its page
        k = k > n ? n : k;
        memcpy(b, s, k);
        eepromemu_flash_write((void *)(NOR_BASE + off), b, k);
        off += k;
        s += k;
        n -= k;
    }
    return 0;
}

// ----------------------------------------------------------------- audio ---
#ifndef MOMENTUM_BENCH
static volatile bool coreReady;                  // the audio updates start before setup(): silence until the core is up
class AudioFelucca : public AudioStream
{
public:
    AudioFelucca() : AudioStream(0, nullptr) {}
    void update() override
    {
        static int32_t buf[2 * AUDIO_BLOCK_SAMPLES];
        if (!coreReady)
            return;
        if (audioHush) {                         // a flash erase is coming: no blocks, so the outputs send silence
            if (audioHush < 3)
                audioHush++;
            return;
        }
        audio_block_t *l = allocate(), *r = allocate();
        fel_render(buf, AUDIO_BLOCK_SAMPLES, budget);
        if (!l || !r) {
            if (l) release(l);
            if (r) release(r);
            return;
        }
        for (int i = 0; i < AUDIO_BLOCK_SAMPLES; i++) {
            l->data[i] = (int16_t)__SSAT(buf[2 * i] >> 8, 16);
            r->data[i] = (int16_t)__SSAT(buf[2 * i + 1] >> 8, 16);
        }
        transmit(l, 0);
        transmit(r, 1);
        release(l);
        release(r);
    }
    uint32_t budget = (uint32_t)((uint64_t)F_CPU_ACTUAL * AUDIO_BLOCK_SAMPLES / 44118u);
};
static AudioFelucca felucca;
static AudioOutputI2S i2s;
static AudioOutputUSB usbAudio;
static AudioConnection c0(felucca, 0, i2s, 0), c1(felucca, 1, i2s, 1);
static AudioConnection c2(felucca, 0, usbAudio, 0), c3(felucca, 1, usbAudio, 1);
#endif

// --------------------------------------------------------------- display ---
static ILI9341_t3n tft(TFT_CS, TFT_DC, TFT_RST, TFT_MOSI, TFT_SCLK, TFT_MISO);
#define FRAME_BUFFER_BYTES (5 * 32768)
static uint16_t frameBuffer[FRAME_BUFFER_BYTES / 2] __attribute__((section(".framebuffer"), aligned(32768), used));
// The frame buffer: five 32 KiB blocks of RAM2 the MPU marks as not cached (regions 14 and 15), so the SPI DMA needs
// no cache cleaning (Momentum's uiSetupFrameBuffer)
static void setupFrameBuffer()
{
    const uint32_t start = (uint32_t)frameBuffer;
    arm_dcache_flush_delete(frameBuffer, FRAME_BUFFER_BYTES);
    __disable_irq();
    for (uint32_t w = 0; w < 2; w++) {
        const uint32_t base = 0x20200000 + w * 0x40000;
        uint32_t disabled = 0xFF;
        for (uint32_t k = 0; k < 8; k++) {
            const uint32_t block = base + k * 0x8000;
            if (block >= start && block < start + FRAME_BUFFER_BYTES)
                disabled &= ~(1u << k);
        }
        SCB_MPU_RBAR = base | SCB_MPU_RBAR_VALID | SCB_MPU_RBAR_REGION(14 + w);
        SCB_MPU_RASR = disabled == 0xFF ? 0 : SCB_MPU_RASR_TEX(1) | SCB_MPU_RASR_AP(3) | SCB_MPU_RASR_XN |
                                                  SCB_MPU_RASR_SRD(disabled) | SCB_MPU_RASR_SIZE(17) | SCB_MPU_RASR_ENABLE;
    }
    asm volatile("dsb");
    asm volatile("isb");
    __enable_irq();
    memset(frameBuffer, 0, sizeof frameBuffer);
    tft.setFrameBuffer(frameBuffer);
}

// ------------------------------------------------------------------ LEDs ---
static void leds(uint8_t r, uint8_t g)
{
    static int16_t last = -1;
    const int16_t v = (int16_t)(r << 8 | g);
    if (v == last)
        return;
    last = v;
    // The 595s need the data settled before each clock edge: with no gap at 600 MHz they took the previous bit,
    // and every LED showed its right-hand neighbour's state (Momentum's own driver is slow digitalWrite).
    digitalWriteFast(latchPin, LOW);
    for (int i = 0; i < 8; i++) {
        digitalWriteFast(dataPinR, (r & 0x80) != 0);
        digitalWriteFast(dataPinG, (g & 0x80) != 0);
        r <<= 1;
        g <<= 1;
        delayNanoseconds(200);
        digitalWriteFast(clockPin, HIGH);
        delayNanoseconds(200);
        digitalWriteFast(clockPin, LOW);
    }
    delayNanoseconds(200);
    digitalWriteFast(latchPin, HIGH);
    delayNanoseconds(200);
}

// --------------------------------------------------------------- buttons ---
// The ten buttons sit on the first four positions of the three input shift registers (Momentum's ButtonPlex74165);
// read here as raw states, the UI makes taps, holds and combos of them. Shift index -> the UI's bit (B1..B8, VOL UP,
// VOL DOWN); -1: not connected
static const int8_t BTN_MAP[12] = {9, 8, -1, 7, 6, -1, 4, 3, 5, 1, 0, 2};
static uint32_t buttonsRaw()
{
    uint32_t m = 0;
    digitalWriteFast(pinLD, LOW);
    delayNanoseconds(150);
    digitalWriteFast(pinLD, HIGH);
    for (unsigned s = 0; s < 4; s++) {
        if (s) {
            digitalWriteFast(pinCLK, HIGH);
            delayNanoseconds(50);
        }
        const uint8_t v[3] = {(uint8_t)digitalReadFast(srB), (uint8_t)digitalReadFast(srA), (uint8_t)digitalReadFast(srC)};
        for (unsigned k = 0; k < 3; k++) {
            int8_t b = BTN_MAP[s * 3 + k];
            if (b >= 0 && v[k] == LOW)
                m |= 1u << b;
        }
        if (s) {
            digitalWriteFast(pinCLK, LOW);
            delayNanoseconds(50);
        }
    }
    return m;
}
static uint32_t buttonsDebounced()               // a state kept for three reads a millisecond apart
{
    static uint32_t stable, last, count, t;
    if (millis() == t)
        return stable;
    t = millis();
    const uint32_t m = buttonsRaw();
    if (m != last) {
        last = m;
        count = 0;
    } else if (count < 3 && ++count == 3)
        stable = m;
    return stable;
}

// --------------------------------------------------------------- encoders ---
static EncPlex74165 encoders(8, pinLD, pinCLK, srB, srA, srC);
static const uint8_t ENC_MAP[4] = {1, 3, 0, 2};   // shift position - 4 (TR, BR, TL, BL) -> the UI's (TL, TR, BL, BR)
static void encoderCallback(unsigned idx, int value, int delta)
{
    (void)value;
    if (idx >= 4 && idx < 8)
        fel_ui_enc(ENC_MAP[idx - 4], delta);
}
static void encoderButtonCallback(unsigned idx, int state)
{
    if (idx < 4 || idx >= 8)
        return;
    if (state == HIGH)
        fel_ui_push(ENC_MAP[idx - 4], 0);
    else if (state == HELD)
        fel_ui_push(ENC_MAP[idx - 4], 1);
}

// ------------------------------------------------------------------- MIDI ---
static USBHost usbHost;
static USBHub hub1(usbHost);
static MIDIDevice_BigBuffer usbHostMIDI(usbHost);

static uint32_t packetOf(uint8_t type, uint8_t ch, uint8_t d1, uint8_t d2)   // a USB-MIDI packet
{
    uint8_t st = type < 0xF0 ? (uint8_t)(type | ((ch - 1) & 15)) : type;
    uint8_t cin = type < 0xF0 ? (uint8_t)(type >> 4) : 0x0F;
    return (uint32_t)cin | (uint32_t)st << 8 | (uint32_t)d1 << 16 | (uint32_t)d2 << 24;
}

// TRS MIDI in: bytes to packets (running status; real-time bytes may come between; SysEx skipped)
static void trsByte(uint8_t b)
{
    static uint8_t status, d[2], n, need;
    if (b >= 0xF8) {                             // real time
        fel_midi_in(0x0Fu | (uint32_t)b << 8, 2);
        return;
    }
    if (b & 0x80) {
        status = b < 0xF0 ? b : 0;               // (system common, SysEx: not taken)
        n = 0;
        need = (b & 0xE0) == 0xC0 ? 1 : 2;
        return;
    }
    if (!status)
        return;
    d[n++] = b;
    if (n >= need) {
        fel_midi_in((uint32_t)(status >> 4) | (uint32_t)status << 8 | (uint32_t)d[0] << 16 |
                    (uint32_t)(need > 1 ? d[1] : 0) << 24, 2);
        n = 0;
    }
}

static void midiIn()
{
    for (int i = 0; i < 32 && usbMIDI.read(); i++) {
        uint8_t t = usbMIDI.getType();
        if (t != usbMIDI.SystemExclusive)
            fel_midi_in(packetOf(t, usbMIDI.getChannel(), usbMIDI.getData1(), usbMIDI.getData2()), 1);
    }
    usbHost.Task();
    for (int i = 0; i < 32 && usbHostMIDI.read(); i++) {
        uint8_t t = usbHostMIDI.getType();
        if (t != usbHostMIDI.SystemExclusive)
            fel_midi_in(packetOf(t, usbHostMIDI.getChannel(), usbHostMIDI.getData1(), usbHostMIDI.getData2()), 1);
    }
    for (int i = 0; i < 64 && Serial1.available(); i++)
        trsByte((uint8_t)Serial1.read());
}

// MIDI out: each packet the core sends to USB, the USB host port and TRS
static void midiOut()
{
    bool sent = false;
    uint32_t p;
    while ((p = fel_midi_out()) != 0) {
        uint8_t st = (uint8_t)(p >> 8), d1 = (uint8_t)(p >> 16), d2 = (uint8_t)(p >> 24);
        if (st >= 0xF8) {
            usbMIDI.sendRealTime(st);
            usbHostMIDI.sendRealTime(st);
            Serial1.write(st);
        } else if (st >= 0x80 && st < 0xF0) {
            const uint8_t type = st & 0xF0, ch = (uint8_t)((st & 15) + 1);
            const bool two = type != 0xC0 && type != 0xD0;
            usbMIDI.send(type, d1, d2, ch, 0);
            usbHostMIDI.send(type, d1, d2, ch);
            Serial1.write(st);
            Serial1.write(d1);
            if (two)
                Serial1.write(d2);
        }
        sent = true;
    }
    if (sent)
        usbMIDI.send_now();
}


// ------------------------------------------------------- development ---
#ifdef MOMENTUM_DEV_SERIAL
// USB serial commands (pio run -e teensymm_dev), for remote checks:
//   'S'            the frame: "FB" then 320x240 RGB565 little-endian
//   'T' n / 'H' n  tap / hold (700 ms) button n (0..7 B1..B8, 8 VOL UP, 9 VOL DOWN)
//   'E' e c        turn encoder e (0 TL 1 TR 2 BL 3 BR) by c counts (a signed byte; 4 counts a detent)
//   'P' e / 'Q' e  push / hold-push encoder e        'C'  the render's load
static uint32_t devMask, devUntil;
static void devSerial()
{
    if (devMask && (int32_t)(millis() - devUntil) >= 0)
        devMask = 0;
    if (Serial.available() < 1)
        return;
    const int c = Serial.peek();
    const int need = (c == 'E') ? 3 : (c == 'T' || c == 'H' || c == 'P' || c == 'Q') ? 2 : 1;
    if (Serial.available() < need)
        return;
    uint8_t a[3] = {0, 0, 0};
    for (int i = 0; i < need; i++)
        a[i] = (uint8_t)Serial.read();
    switch (a[0]) {
    case 'S':
        Serial.write("FB", 2);
        Serial.write((const uint8_t *)tft.getFrameBuffer(), 320 * 240 * 2);
        Serial.flush();
        break;
    case 'T':
    case 'H':
        devMask = 1u << (a[1] % 10);
        devUntil = millis() + (a[0] == 'T' ? 80 : 700);
        break;
    case 'E': {
        const int n = (int8_t)a[2];
        for (int i = 0; i < (n < 0 ? -n : n); i++)
            fel_ui_enc(a[1] & 3, n < 0 ? -1 : 1);
        break;
    }
    case 'P':
    case 'Q':
        fel_ui_push(a[1] & 3, a[0] == 'Q');
        break;
    case 'C':
        Serial.printf("cpu %u%%\n", (unsigned)fel_cpu_pct());
        break;
    case 'L': {                                  // the LED bytes the UI asks for (bit n = B(n+1))
        uint8_t r, g;
        fel_ui_leds(&r, &g);
        Serial.printf("leds r %02x g %02x\n", r, g);
        break;
    }
    case 'R':                                    // a restart (a persistence check)
        SCB_AIRCR = 0x05FA0004;
        break;
    case 'N': {                                  // the NOR image: erase, write, read back a spare sector
        static uint8_t w[256], r[256];
        for (int i = 0; i < 256; i++)
            w[i] = (uint8_t)(i * 7 + 3);
        int e = port_nor_erase(0xF0000), p = port_nor_prog(0xF0000, w, 256), rd = port_nor_read(0xF0000, r, 256);
        Serial.printf("nor ok %d erase %d prog %d read %d match %d\n", norOk, e, p,
                      rd, !memcmp(w, r, 256));
        break;
    }
    }
}
#endif

// -------------------------------------------------------------- the loop ---
void setup()
{
    ARM_DEMCR |= ARM_DEMCR_TRCENA;
    ARM_DWT_CTRL |= ARM_DWT_CTRL_CYCCNTENA;
    extern uint32_t _felucca_ram2_start, _felucca_ram2_end;   // Felucca's pool and noinit (momentum_felucca.ld)
    memset(&_felucca_ram2_start, 0, (uint8_t *)&_felucca_ram2_end - (uint8_t *)&_felucca_ram2_start);

    pinMode(latchPin, OUTPUT);
    pinMode(clockPin, OUTPUT);
    pinMode(dataPinG, OUTPUT);
    pinMode(dataPinR, OUTPUT);
    pinMode(pinLD, OUTPUT);
    pinMode(pinCLK, OUTPUT);
    pinMode(srA, INPUT);
    pinMode(srB, INPUT);
    pinMode(srC, INPUT);
    digitalWriteFast(pinLD, HIGH);
    leds(0, 0x80);

    tft.begin(70000000, 80000000);
    setupFrameBuffer();
    tft.useFrameBuffer(true);
    tft.setRotation(1);
    tft.fillScreen(ILI9341_BLACK);
    tft.updateScreen();

    encoders.begin(CountMode::full);
    encoders.attachCallback(encoderCallback);
    encoders.attachBtnCallback(encoderButtonCallback);

    Serial1.begin(31250, SERIAL_8N1);
    usbHost.begin();

    norOk = norOpen();
#ifdef MOMENTUM_BENCH
    fel_boot();
    fel_test_play();
    for (;;) {                                   // the render's cost, no audio out
        static int32_t buf[128];
        uint32_t sum = 0, worst = 0, n = 0, t1 = millis();
        while (millis() - t1 < 2000) {
            uint32_t c = ARM_DWT_CYCCNT;
            fel_render(buf, 64, 0);
            c = ARM_DWT_CYCCNT - c;
            sum += c / 64;
            worst = c > worst ? c : worst;
            n++;
            fel_ms_set(millis());
            delayMicroseconds(800);
        }
        const float block = (float)F_CPU_ACTUAL * 64 / 44118;
        Serial.printf("render mean %.1f%% worst %.1f%% of a 64-frame block\n", sum * 64.0f / n / block * 100, worst / block * 100);
    }
#else
    AudioMemory(16);
    fel_ms_set(millis());
    fel_boot();
    fel_ui_init();
    coreReady = true;
#endif
}

void loop()
{
#ifndef MOMENTUM_BENCH
    static uint32_t lastFrame;
    fel_ms_set(millis());
    encoders.read();
#ifdef MOMENTUM_DEV_SERIAL
    devSerial();
    fel_ui_poll(buttonsDebounced() | devMask);
#else
    fel_ui_poll(buttonsDebounced());
#endif
    midiIn();
    midiOut();
    {
        uint8_t r, g;
        fel_ui_leds(&r, &g);
        leds(r, g);
    }
    // a frame when the last one has gone out, at most every 20 ms
    if (!tft.asyncUpdateActive() && millis() - lastFrame >= 20) {
        lastFrame = millis();
        fel_ui_frame(tft.getFrameBuffer());
        tft.updateScreenAsync(false);
    }
#endif
}
