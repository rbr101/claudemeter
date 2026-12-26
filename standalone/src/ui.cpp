#include "ui.h"
#include <lvgl.h>
#include <time.h>

static const uint32_t BG = 0x111214, CARD = 0x1D1F24, TRACK = 0x34373F, TEXT = 0xF2F2EE, DIM = 0xA6A8AF,
                      ACCENT = 0xD97757, GREEN = 0x5FB27A, AMBER = 0xE0A83E, RED = 0xE0605A;

static Config cfg;

static lv_obj_t* label(lv_obj_t* parent, const lv_font_t* font, uint32_t color, int x, int y, const char* text = "") {
    lv_obj_t* l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    lv_obj_set_pos(l, x, y);
    lv_label_set_text(l, text);
    return l;
}

static lv_obj_t* button(int x, int y, int w, int h, uint32_t bg, uint32_t fg, const char* text, lv_event_cb_t cb) {
    lv_obj_t* b = lv_button_create(lv_screen_active());
    lv_obj_set_pos(b, x, y);
    lv_obj_set_size(b, w, h);
    lv_obj_set_style_bg_color(b, lv_color_hex(bg), 0);
    lv_obj_set_style_shadow_width(b, 0, 0);
    lv_obj_set_style_radius(b, 8, 0);
    lv_obj_set_style_bg_color(b, lv_color_hex(CARD), LV_STATE_DISABLED);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_set_style_text_color(b, lv_color_hex(fg), 0);
    lv_obj_set_style_text_color(b, lv_color_hex(DIM), LV_STATE_DISABLED);
    lv_obj_t* l = lv_label_create(b);   // takes its color from the button
    lv_obj_set_style_text_font(l, &lv_font_montserrat_16, 0);
    lv_label_set_text(l, text);
    lv_obj_center(l);
    return b;
}

static lv_obj_t* blank() {
    lv_obj_t* s = lv_screen_active();
    lv_obj_clean(s);
    lv_obj_set_style_bg_color(s, lv_color_hex(BG), 0);
    lv_obj_remove_flag(s, LV_OBJ_FLAG_SCROLLABLE);
    return s;
}

// ---- Setup ----

void uiSetup(const PortalInfo& p, bool canGoBack) {
    lv_obj_t* s = blank();
    label(s, &lv_font_montserrat_28, TEXT, 20, 14, "Instellen");

    // Scanning this joins the network.
    const String join = "WIFI:T:WPA;S:" + p.ssid + ";P:" + p.password + ";;";
    lv_obj_t* qr = lv_qrcode_create(s);
    lv_qrcode_set_size(qr, 150);
    lv_qrcode_set_dark_color(qr, lv_color_black());
    lv_qrcode_set_light_color(qr, lv_color_white());
    lv_qrcode_update(qr, join.c_str(), join.length());
    lv_obj_set_style_border_color(qr, lv_color_white(), 0);
    lv_obj_set_style_border_width(qr, 8, 0);
    lv_obj_set_pos(qr, 20, 66);

    label(s, &lv_font_montserrat_16, DIM, 206, 62, "1. Verbind met dit wifi-netwerk");
    label(s, &lv_font_montserrat_20, TEXT, 206, 84, p.ssid.c_str());
    label(s, &lv_font_montserrat_16, DIM, 206, 114, "Wachtwoord");
    label(s, &lv_font_montserrat_20, TEXT, 206, 136, p.password.c_str());
    label(s, &lv_font_montserrat_16, DIM, 206, 172, "2. Open in je browser");
    label(s, &lv_font_montserrat_20, ACCENT, 206, 194, "http://192.168.4.1");
    if (canGoBack)
        button(370, 10, 96, 40, CARD, TEXT, "Terug", [](lv_event_t*) { ESP.restart(); });
}

// ---- Meter ----

struct Card { lv_obj_t *pct, *bar, *line1, *line2; };
static Card session, week;
static lv_obj_t *lblClock, *lblStatus, *btnMeasure;

static Card card(int x, const char* title) {
    lv_obj_t* c = lv_obj_create(lv_screen_active());
    lv_obj_set_pos(c, x, 46);
    lv_obj_set_size(c, 225, 166);
    lv_obj_set_style_bg_color(c, lv_color_hex(CARD), 0);
    lv_obj_set_style_border_width(c, 0, 0);
    lv_obj_set_style_radius(c, 12, 0);
    lv_obj_set_style_pad_all(c, 14, 0);
    lv_obj_remove_flag(c, LV_OBJ_FLAG_SCROLLABLE);
    label(c, &lv_font_montserrat_16, DIM, 0, 0, title);
    Card r;
    r.pct = label(c, &lv_font_montserrat_48, TEXT, 0, 18);
    r.bar = lv_bar_create(c);
    lv_obj_set_pos(r.bar, 0, 76);
    lv_obj_set_size(r.bar, 197, 12);
    lv_obj_set_style_bg_color(r.bar, lv_color_hex(TRACK), 0);
    lv_obj_set_style_bg_opa(r.bar, LV_OPA_COVER, 0);
    r.line1 = label(c, &lv_font_montserrat_16, TEXT, 0, 98);
    r.line2 = label(c, &lv_font_montserrat_16, DIM, 0, 118);
    return r;
}

void uiMeter(const Config& c) {
    cfg = c;
    lv_obj_t* s = blank();
    label(s, &lv_font_montserrat_20, TEXT, 14, 12, "Claude-verbruik");
    lblClock = label(s, &lv_font_montserrat_20, TEXT, 0, 0);
    lv_obj_align(lblClock, LV_ALIGN_TOP_RIGHT, -14, 12);
    session = card(10, "Sessie (5 uur)");
    week = card(245, "Week");
    lblStatus = label(s, &lv_font_montserrat_16, DIM, 14, 222);
    lv_obj_set_width(lblStatus, 270);
    btnMeasure = button(296, 220, 116, 44, ACCENT, BG, "Meet nu", [](lv_event_t*) { meterRequest(); });
    button(420, 220, 50, 44, CARD, TEXT, LV_SYMBOL_SETTINGS, [](lv_event_t*) {
        flagSet(Flag::Setup);
        ESP.restart();
    });
}

static void setText(lv_obj_t* l, const char* t) {
    if (strcmp(lv_label_get_text(l), t)) lv_label_set_text(l, t);
}

static void show(Card& c, float pct, int64_t reset, int64_t now) {
    char b[40];
    const int p = (int)(pct + 0.5f);
    snprintf(b, sizeof(b), "%d%%", p);
    setText(c.pct, b);
    if (lv_bar_get_value(c.bar) != min(p, 100)) lv_bar_set_value(c.bar, min(p, 100), LV_ANIM_OFF);
    lv_obj_set_style_bg_color(c.bar, lv_color_hex(p >= 90 ? RED : p >= 70 ? AMBER : GREEN), LV_PART_INDICATOR);
    if (reset <= now) return;

    static const char* DAYS[] = {"zo", "ma", "di", "wo", "do", "vr", "za"};
    const time_t at = reset, today = now;
    struct tm r, t;
    localtime_r(&at, &r);
    localtime_r(&today, &t);
    if (r.tm_yday == t.tm_yday) snprintf(b, sizeof(b), "Reset om %02d:%02d", r.tm_hour, r.tm_min);
    else snprintf(b, sizeof(b), "Reset %s %02d:%02d", DAYS[r.tm_wday], r.tm_hour, r.tm_min);
    setText(c.line1, b);
    const int m = (int)((reset - now + 59) / 60);
    if (m >= 1440)    snprintf(b, sizeof(b), "over %d d %d u", m / 1440, m % 1440 / 60);
    else if (m >= 60) snprintf(b, sizeof(b), "over %d u %d min", m / 60, m % 60);
    else              snprintf(b, sizeof(b), "over %d min", m);
    setText(c.line2, b);
}

static void showNone(Card& c, const char* line1, const char* line2) {
    setText(c.pct, "-");
    lv_bar_set_value(c.bar, 0, LV_ANIM_OFF);
    setText(c.line1, line1);
    setText(c.line2, line2);
}

void uiUpdate(const MeterState& s) {
    const int64_t now = time(nullptr);
    const Usage& u = s.usage;
    char b[96] = "";

    if (s.clock) {
        const time_t t = now;
        struct tm l;
        localtime_r(&t, &l);
        snprintf(b, sizeof(b), "%02d:%02d", l.tm_hour, l.tm_min);
        setText(lblClock, b);
    }

    if (!s.clock || !u.valid) {
        showNone(session, "", "");
        showNone(week, "", "");
    } else {
        if (windowRunning(u, now)) show(session, u.sessionPct, u.sessionReset, now);
        else if (u.hasSession)     showNone(session, "Geen venster actief", "");
        else                       showNone(session, "Geen limiet", "");
        show(week, weekNow(u, now), u.weekReset, now);
        if (u.weekReset <= now) { setText(week.line1, "Reset geweest"); setText(week.line2, ""); }
    }

    uint32_t color = DIM;
    const bool idle = s.clock && !cfg.settings.autoStart && wouldStartWindow(u, now);
    if (!s.online)        { snprintf(b, sizeof(b), "Verbinden met %s", cfg.ssid.c_str()); }
    else if (!s.clock)    { strcpy(b, "Klok gelijkzetten"); }
    else if (s.busy)      { strcpy(b, "Meten"); }
    else if (s.error[0])  { strcpy(b, s.error); color = RED; }
    else if (idle)        { strcpy(b, "Meet nu start een nieuw\n5-uursvenster"); }
    else if (!u.valid)    { strcpy(b, "Nog niet gemeten"); }
    else {
        const int m = (int)((now - u.measuredAt) / 60);
        if (m < 1) strcpy(b, "Zojuist gemeten");
        else       snprintf(b, sizeof(b), "%d min geleden gemeten", m);
    }
    setText(lblStatus, b);
    lv_obj_set_style_text_color(lblStatus, lv_color_hex(color), 0);
    if (s.busy || !s.online || !s.clock) lv_obj_add_state(btnMeasure, LV_STATE_DISABLED);
    else                                 lv_obj_remove_state(btnMeasure, LV_STATE_DISABLED);
}
