// Mac-only: each Joy-Con half as a player of its own, held sideways (DM_JOYCON_SPLIT=1; off by default). macOS joins a left and a right Joy-Con into one GameController
// controller ("Joy-Con (L/R)") and offers no way to split them, so with the switch on front_mac.m ignores GameController's Joy-Con controllers and this file reads each half's
// HID reports instead: nonexclusive, on the main run loop alongside front_mac.m's player slots. Each half is asked for the full report mode (0x30, about 60 per second;
// jc_full_mode), which carries the buttons and the stick; its other bytes (motion) are not used here. Rumble is sent by haptics_apple.m.
// A half takes a player slot as any controller does (pad_slots.h, its Bluetooth serial as the name, so a half that reconnects gets its player back) and is reported to the game
// as a full controller: the stick and the face buttons turned a quarter as a sideways Joy-Con is held (rail with SL / SR up, stick on the left), SL / SR as L / R, the
// half's top button and trigger as ZL / ZR, its + or − as + (so every player can pause), the stick press as LS, and Home (right half) or Capture (left half) as − (a half has no other). No motion for a half (macOS leaves
// its sensor off). Rumble: the game's HD rumble straight to the half (output report 0x10, haptics_apple.m), the only output this file causes.
// Stick centre: the first report's position (the stick at rest when the half connects); range: grows with the largest deflection seen, from a typical half's.
#pragma once
#import <IOKit/hid/IOHIDManager.h>
#import <GameController/GCSyntheticDeviceKeys.h>
#include "dm_input.h"
#include "pad_slots.h"
#include <stdlib.h>

enum { JC_LEFT = 0x2006, JC_RIGHT = 0x2007, JC_RANGE0 = 1100, JC_DEAD = 160 };
typedef struct jc_half {
    IOHIDDeviceRef hid; int right, player, centred; int cx, cy, range[4];
    uint64_t last_btn; int32_t last_x, last_y; uint64_t mode_asked_ns; char serial[64]; uint8_t report[512]; struct jc_half *next;
} jc_half;
static IOHIDManagerRef g_jc_manager;
static jc_half *g_jc_halves;
static int g_jc_split, g_jc_active = 1;
static pad_slots *g_jc_slots;
static void (*g_jc_players_changed)(void);

// A GameController controller this file stands in for: any Joy-Con (a half alone, or the pair macOS joined)
static int jc_skips(NSString *category) { return g_jc_split && [category containsString:@"Joy-Con"]; }

static int32_t jc_axis(jc_half *h, int d, int axis) {   // raw offset from the centre → ±DM_STICK_MAX, with a dead zone; axis 0 x, 1 y
    int k = axis * 2 + (d < 0), a = abs(d);
    if (a > h->range[k]) h->range[k] = a;
    if (a < JC_DEAD) return 0;
    float v = (float)(a - JC_DEAD) / (float)(h->range[k] - JC_DEAD); if (v > 1.f) v = 1.f;
    return (int32_t)((d < 0 ? -v : v) * DM_STICK_MAX);
}
static void jc_publish(jc_half *h, uint64_t btn, int32_t x, int32_t y) {
    if (h->player < 0 || (btn == h->last_btn && x == h->last_x && y == h->last_y)) return;
    h->last_btn = btn; h->last_x = x; h->last_y = y;
    dm_pad_set_player(h->player, btn, x, y, 0, 0);
}
// Full report mode (0x30): a half macOS has not switched over sends only the simple report (0x3F) and only when a button changes, which this file does not read
// (a third half once stayed silent in a game). Asked for as SDL's hidapi driver does: output report 0x01, neutral rumble, subcommand 0x03 with 0x30; again at most once a second
// while simple reports keep coming
static void jc_full_mode(jc_half *h) {
    uint64_t now = now_ns(); if (h->mode_asked_ns && now - h->mode_asked_ns < 1000000000ull) return;
    h->mode_asked_ns = now;
    static uint8_t counter; uint8_t r[12] = {0x01, (uint8_t)(counter++ & 0x0F), 0x00, 0x01, 0x40, 0x40, 0x00, 0x01, 0x40, 0x40, 0x03, 0x30};
    IOReturn e = IOHIDDeviceSetReport(h->hid, kIOHIDReportTypeOutput, 0x01, r, sizeof r);
    if (e != kIOReturnSuccess) LOG("[RED] Joy-Con half: full report mode request failed (0x%x)", e);
}
static void jc_report(void *ctx, IOReturn result, void *sender, IOHIDReportType type, uint32_t report_id, uint8_t *r, CFIndex len) {
    (void)sender; jc_half *h = ctx;
    if (result == kIOReturnSuccess && report_id == 0x3F) { jc_full_mode(h); return; }
    if (result != kIOReturnSuccess || type != kIOHIDReportTypeInput || report_id != 0x30 || len < 12 || h->player < 0) return;
    if (!g_jc_active) { jc_publish(h, 0, 0, 0); return; }
    const uint8_t *s = r + (h->right ? 9 : 6);   // the half's stick: 12-bit x, 12-bit y
    int rx = s[0] | (s[1] & 0x0f) << 8, ry = s[1] >> 4 | s[2] << 4;
    if (!h->centred) { h->cx = rx; h->cy = ry; h->centred = 1; }
    int dx = rx - h->cx, dy = ry - h->cy, x, y;
    uint8_t b = h->right ? r[3] : r[5], mid = r[4];   // r[3]: Y X B A SR SL R ZR; r[5]: Down Up Right Left SR SL L ZL; r[4]: − + RS LS Home Capture
    uint64_t m = 0;
    if (h->right) {   // turned clockwise: X is on the right, A at the bottom, B on the left, Y on top
        x = dy; y = -dx;
        if (b & 0x02) m |= DM_BTN_A; if (b & 0x08) m |= DM_BTN_B; if (b & 0x04) m |= DM_BTN_Y; if (b & 0x01) m |= DM_BTN_X;
        if (b & 0x40) m |= DM_BTN_ZL; if (b & 0x80) m |= DM_BTN_ZR; if (mid & 0x02) m |= DM_BTN_PLUS; if (mid & 0x04) m |= DM_BTN_LS; if (mid & 0x10) m |= DM_BTN_MINUS;
    } else {          // turned counter-clockwise: Down is on the right, Left at the bottom, Up on the left, Right on top
        x = -dy; y = dx;
        if (b & 0x01) m |= DM_BTN_A; if (b & 0x08) m |= DM_BTN_B; if (b & 0x02) m |= DM_BTN_Y; if (b & 0x04) m |= DM_BTN_X;
        if (b & 0x40) m |= DM_BTN_ZL; if (b & 0x80) m |= DM_BTN_ZR; if (mid & 0x01) m |= DM_BTN_PLUS; if (mid & 0x08) m |= DM_BTN_LS; if (mid & 0x20) m |= DM_BTN_MINUS;
    }
    if (b & 0x20) m |= DM_BTN_L; if (b & 0x10) m |= DM_BTN_R;
    jc_publish(h, m, jc_axis(h, x, 1), jc_axis(h, y, 0));   // the turned x is the raw y axis and the turned y the raw x axis: each keeps its own range
}
// Rumble: each half through its own HID report (haptics_apple.m dm_haptics_apple_joycon); GameController's haptics for the joined pair play nothing on the halves
static void jc_haptics(void) {
    if (!g_jc_split) return;
    for (jc_half *h = g_jc_halves; h; h = h->next) if (h->player >= 0) dm_haptics_apple_joycon(h->player, h->hid);
}
static const char *jc_name(const jc_half *h) { return h->right ? "Joy-Con (R)" : "Joy-Con (L)"; }
static void jc_take(jc_half *h) {
    if (h->player >= 0) return;
    char key[96]; snprintf(key, sizeof key, "%s %s", jc_name(h), h->serial);
    h->player = pad_slot_take(g_jc_slots, h, key);
    if (h->player < 0) { LOG("controller '%s' connected: all %d players are taken, not used", jc_name(h), DM_PLAYERS); return; }
    h->last_btn = ~0ull;   // the next report publishes
    LOG("controller '%s' connected: player %d (npad %u), held sideways (DM_JOYCON_SPLIT)", jc_name(h), h->player + 1, dm_player_npad(h->player));
}
static void jc_found(void *ctx, IOReturn result, void *sender, IOHIDDeviceRef hid) {
    (void)ctx; (void)sender;
    if (result != kIOReturnSuccess || IOHIDDeviceGetProperty(hid, CFSTR(kIOHIDGCSyntheticDeviceKey)) == kCFBooleanTrue) return;
    for (jc_half *h = g_jc_halves; h; h = h->next) if (h->hid == hid) return;
    int pid = 0; CFNumberRef pn = IOHIDDeviceGetProperty(hid, CFSTR(kIOHIDProductIDKey)); if (pn) CFNumberGetValue(pn, kCFNumberIntType, &pid);
    if (pid != JC_LEFT && pid != JC_RIGHT) return;
    jc_half *h = calloc(1, sizeof *h); if (!h) { LOG("[RED] Joy-Con halves: cannot allocate device state"); return; }
    h->hid = (IOHIDDeviceRef)CFRetain(hid); h->right = pid == JC_RIGHT; h->player = -1;
    for (int k = 0; k < 4; k++) h->range[k] = JC_RANGE0;
    CFStringRef sn = IOHIDDeviceGetProperty(hid, CFSTR(kIOHIDSerialNumberKey));
    if (!sn || !CFStringGetCString(sn, h->serial, sizeof h->serial, kCFStringEncodingUTF8)) h->serial[0] = 0;
    h->next = g_jc_halves; g_jc_halves = h;
    IOHIDDeviceRegisterInputReportCallback(hid, h->report, sizeof h->report, jc_report, h);
    jc_full_mode(h);
    jc_take(h);
    if (g_jc_players_changed) g_jc_players_changed();
    jc_haptics();
}
static void jc_removed(void *ctx, IOReturn result, void *sender, IOHIDDeviceRef hid) {
    (void)ctx; (void)result; (void)sender;
    jc_half **link = &g_jc_halves;
    while (*link && (*link)->hid != hid) link = &(*link)->next;
    if (!*link) return;
    jc_half *h = *link; *link = h->next;
    IOHIDDeviceRegisterInputReportCallback(hid, h->report, sizeof h->report, NULL, NULL);   // while its buffer still exists; the main run loop serializes this with the reports
    if (h->player >= 0) {
        LOG("controller '%s' disconnected: player %d (npad %u) is free", jc_name(h), h->player + 1, dm_player_npad(h->player));
        pad_slot_free(g_jc_slots, h); dm_pad_set_player(h->player, 0, 0, 0, 0, 0); dm_haptics_apple_joycon(h->player, NULL);
    }
    CFRelease(h->hid); free(h);
    if (g_jc_players_changed) g_jc_players_changed();
    jc_haptics();
}
// Focus: out of focus a half's buttons and stick are released (front_mac.m input_release); back in focus the next report (within ~16 ms) publishes its state again
static void jc_active(int active) {
    g_jc_active = active;
    for (jc_half *h = g_jc_halves; h; h = h->next) if (h->player >= 0) { if (!active) dm_pad_set_player(h->player, 0, 0, 0, 0, 0); h->last_btn = ~0ull; }
}
static void jc_open(void);
static void jc_start(pad_slots *slots, void (*players_changed)(void)) {
    g_jc_slots = slots; g_jc_players_changed = players_changed;
    const char *e = getenv("DM_JOYCON_SPLIT"); g_jc_split = e && atoi(e) > 0;
    if (g_jc_split) jc_open();
}
// The settings panel switches it while the game runs (front_mac.m): on opens the HID manager (the halves found take player slots; front_mac.m then lets go of the GameController
// Joy-Con), off closes it and frees the halves' players (front_mac.m then takes the Joy-Con as GameController controllers again)
static void jc_set(int on) {
    if (on == (g_jc_manager != NULL)) { g_jc_split = on; return; }
    if (on) { g_jc_split = 1; jc_open(); return; }
    while (g_jc_halves) jc_removed(NULL, kIOReturnSuccess, NULL, g_jc_halves->hid);
    IOHIDManagerUnscheduleFromRunLoop(g_jc_manager, CFRunLoopGetMain(), kCFRunLoopCommonModes); IOHIDManagerClose(g_jc_manager, kIOHIDOptionsTypeNone);
    CFRelease(g_jc_manager); g_jc_manager = NULL; g_jc_split = 0;
    LOG("front end: Joy-Con are GameController controllers again (DM_JOYCON_SPLIT=0)");
}
static void jc_open(void) {
    g_jc_manager = IOHIDManagerCreate(kCFAllocatorDefault, kIOHIDOptionsTypeNone);
    if (!g_jc_manager) { g_jc_split = 0; LOG("[RED] Joy-Con halves: no HID manager; Joy-Con stay GameController controllers"); return; }
    IOHIDManagerSetDeviceMatchingMultiple(g_jc_manager, (__bridge CFArrayRef)@[@{@kIOHIDVendorIDKey: @0x057E, @kIOHIDProductIDKey: @(JC_LEFT)},
                                                                             @{@kIOHIDVendorIDKey: @0x057E, @kIOHIDProductIDKey: @(JC_RIGHT)}]);
    IOHIDManagerRegisterDeviceMatchingCallback(g_jc_manager, jc_found, NULL);
    IOHIDManagerRegisterDeviceRemovalCallback(g_jc_manager, jc_removed, NULL);
    IOHIDManagerScheduleWithRunLoop(g_jc_manager, CFRunLoopGetMain(), kCFRunLoopCommonModes);
    IOReturn r = IOHIDManagerOpen(g_jc_manager, kIOHIDOptionsTypeNone);   // nonexclusive; GameController keeps the device
    if (r != kIOReturnSuccess) {
        LOG("[RED] Joy-Con halves: cannot open HID (0x%x); Joy-Con stay GameController controllers", r);
        IOHIDManagerUnscheduleFromRunLoop(g_jc_manager, CFRunLoopGetMain(), kCFRunLoopCommonModes);
        CFRelease(g_jc_manager); g_jc_manager = NULL; g_jc_split = 0; return;
    }
    LOG("front end: each Joy-Con half is a player of its own, held sideways (DM_JOYCON_SPLIT=1)");
}
