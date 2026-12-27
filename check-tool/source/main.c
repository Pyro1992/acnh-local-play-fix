// Shows what the console allows a game for local play, and which local lobbies
// are on the air. Changes nothing.
#include <switch.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

static bool de;
static FILE *lf;
#define T(g, e) (de ? (g) : (e))

static void out(const char *f, ...) {
    va_list a;
    va_start(a, f); vprintf(f, a); va_end(a);
    if (lf) { va_start(a, f); vfprintf(lf, f, a); va_end(a); fflush(lf); }
    consoleUpdate(NULL);
}

#define ACNH_LCID 0x01006F8002326000ull
static const u64 titles[] = {0x04006F8002326000ull, 0x01006F8002326000ull};

static void hex(const char *name, const u8 *p, int n) {
    if (!lf) return;
    fprintf(lf, "    %s:", name);
    for (int i = 0; i < n; i++) fprintf(lf, " %02x", p[i]);
    fprintf(lf, "\n");
}

static void show_titles(void) {
    out("\n%s\n", T("== Installierte Spieldaten ==", "== Installed control data =="));
    Result rc = nsInitialize();
    if (R_FAILED(rc)) { out("ns: 0x%x\n", rc); return; }
    NsApplicationControlData *c = malloc(sizeof(*c));
    for (int t = 0; c && t < 2; t++) {
        const NsApplicationControlSource src[] = {NsApplicationControlSource_StorageOnly, NsApplicationControlSource_CacheOnly};
        for (int s = 0; s < 2; s++) {
            u64 size = 0;
            memset(c, 0, sizeof(*c));
            rc = nsGetApplicationControlData(src[s], titles[t], c, sizeof(*c), &size);
            if (R_FAILED(rc)) { out("%016lx (%s): 0x%x\n", titles[t], s ? "cache" : "storage", rc); continue; }
            const u8 *n = (const u8 *)c;
            char ver[17] = {0}; memcpy(ver, n + 0x3060, 16);
            out("%016lx (%s) v%s\n", titles[t], s ? "cache" : "storage", ver);
            bool ok = false; u64 last = 0;
            for (int i = 0; i < 8; i++) {
                u64 id; memcpy(&id, n + 0x30B0 + 8 * i, 8);
                if (id != last) out("  LocalCommunicationId[%d] %016lx\n", i, id);
                last = id; ok |= id == ACNH_LCID;
            }
            out("  -> %s\n", ok ? T("ID fuer Animal ist ERLAUBT", "the ID of Animal Crossing is ALLOWED") : T("ID fuer Animal FEHLT!", "the ID of Animal Crossing is MISSING!"));
            hex("3000", n + 0x3000, 0x200); hex("3200", n + 0x3200, 0x20); hex("3448", n + 0x3448, 0x88); hex("34d0", n + 0x34d0, 0x20);
        }
    }
    free(c);
    nsExit();
}

static LdnNetworkInfo nets[24];

static void scan(LdnProtocol proto) {
    out("\n%s %d ==\n", T("== Lobbys in Reichweite, Funkmodus", "== Lobbies on the air, protocol"), proto);
    Result rc = ldnInitialize(LdnServiceType_User);
    if (R_FAILED(rc)) { out("ldnInitialize 0x%x\n", rc); return; }
    if (proto != LdnProtocol_NX) {
        rc = ldnSetProtocol(proto);
        if (R_FAILED(rc)) out("SetProtocol 0x%x\n", rc);
    }
    rc = ldnOpenStation();
    if (R_FAILED(rc)) out("OpenStation 0x%x\n", rc);
    int found = 0;
    for (int round = 0; R_SUCCEEDED(rc) && round < 4; round++) {
        LdnScanFilter f; memset(&f, 0, sizeof(f)); // no filter: every lobby.
        s32 n = 0;
        rc = ldnScan(0, &f, nets, 24, &n);
        if (R_FAILED(rc)) { out("Scan 0x%x\n", rc); break; }
        for (int i = 0; i < n; i++) {
            const LdnNetworkInfo *w = &nets[i];
            found++;
            out("[%d] ID %016lx %s\n", round + 1, w->network_id.intent_id.local_communication_id,
                (u64)w->network_id.intent_id.local_communication_id == ACNH_LCID ? "<- ANIMAL CROSSING" : "");
            out("    scene %u ch %d level %d players %u/%d ver %d platform %u policy %u sec %u v%u\n", w->network_id.intent_id.scene_id, w->common.channel,
                w->common.link_level, w->node_count, w->node_count_max, w->nodes[0].local_communication_version, w->nodes[0].platform,
                w->station_accept_policy, w->security_mode, w->version);
            hex("adv", w->advertise_data, w->advertise_data_size > 0x180 ? 0x180 : w->advertise_data_size);
        }
    }
    if (R_SUCCEEDED(rc) && !found) out("%s\n", T("nichts gefunden", "nothing found"));
    ldnCloseStation();
    ldnExit();
}

int main(void) {
    consoleInit(NULL);
    u64 code = 0; SetLanguage lang = SetLanguage_ENUS;
    if (R_SUCCEEDED(setInitialize())) {
        if (R_SUCCEEDED(setGetSystemLanguage(&code))) setMakeLanguage(code, &lang);
        setExit();
    }
    de = lang == SetLanguage_DE;
    mkdir("sdmc:/switch", 0777); mkdir("sdmc:/switch/ldn-check", 0777);
    lf = fopen("sdmc:/switch/ldn-check/log.txt", "a");
    if (lf) { time_t t = time(NULL); fprintf(lf, "\n######## %s", ctime(&t)); }
    PadState pad; padConfigureInput(1, HidNpadStyleSet_NpadStandard); padInitializeDefault(&pad);
    out("Animal Crossing Local-Check\n");
    show_titles();
    out("\n%s\n", T("Jetzt auf der anderen Konsole den Flughafen lokal OEFFNEN,\ndann hier A druecken (so oft du willst). + beendet.",
                    "Now OPEN the airport for local play on the other console,\nthen press A here (as often as you like). + quits."));
    consoleUpdate(NULL);
    while (appletMainLoop()) {
        padUpdate(&pad);
        u64 d = padGetButtonsDown(&pad);
        if (d & HidNpadButton_Plus) break;
        if (d & HidNpadButton_A) {
            consoleClear(); out("%s\n", T("Suche laeuft...", "Searching..."));
            scan(LdnProtocol_NX); scan(LdnProtocol_Unknown3);
            out("\n%s\n", T("A = nochmal, + = beenden. Alles steht in switch/ldn-check/log.txt", "A = again, + = quit. All of it is in switch/ldn-check/log.txt"));
        }
        consoleUpdate(NULL);
    }
    if (lf) fclose(lf);
    consoleExit(NULL);
    return 0;
}
