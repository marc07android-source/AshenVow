/* Relics and permanent upgrades. */
#include <string.h>
#include "relics.h"
#include "world.h"
#include "paint.h"

#define P (G.p)

const Relic RELICS[RELIC_COUNT] = {
 { "HERON QUILL",     "YOUR BLADE REACHES 30 PERCENT FARTHER.", 2 },
 { "QUICK TINDER",    "SWING MUCH FASTER.", 3 },
 { "DEEP LAMP",       "EACH HIT GATHERS MORE SOUL.", 2 },
 { "HEARTH KNOT",     "HEAL IN TWO THIRDS OF THE TIME.", 2 },
 { "IRON HUSK",       "TWO EXTRA HEALTH.", 3 },
 { "SPARK MAGNET",    "CINDERS FLY TO YOU. NEARBY KILLS PAY EXTRA.", 1 },
 { "EMBER SKIP",      "DASH AGAIN MUCH SOONER.", 2 },
 { "ANVIL STANCE",    "YOUR OWN HITS NO LONGER PUSH YOU BACK.", 1 },
 { "THORN COIL",      "WHEN HURT, LASH EVERYTHING NEARBY.", 1 },
 { "BRIGHT SPIRIT",   "SPELLS HIT 40 PERCENT HARDER.", 3 },
 { "FRUGAL FLAME",    "SPELLS COST 24 SOUL INSTEAD OF 33.", 2 },
 { "LAST LIGHT",      "AT ONE HEALTH, YOUR BLADE HITS FAR HARDER.", 2 },
 { "GLEANER",         "ENEMIES DROP HALF AGAIN AS MANY CINDERS.", 1 },
 { "STEADY BREATH",   "WALK SLOWLY WHILE HEALING.", 1 },
 { "SHARP RESOLVE",   "CHARGED ATTACKS ARE READY SOONER.", 1 },
 { "MOTH DUST",       "STAY PROTECTED LONGER AFTER A HIT.", 2 },
 { "WISP COMPANION",  "A WISP FIRES AT NEARBY ENEMIES.", 2 },
 { "TWIN EMBER",      "SPIRIT CASTS SEND A SECOND BOLT.", 3 },
 { "KEEN EDGE",       "EVERY THIRD HIT IN A ROW STRIKES TWICE AS HARD.", 3 },
 { "STONE HEART",     "SHRUGS OFF ONE HIT. RECOVERS IN 25 SECONDS.", 3 },
 { "SOUL LEECH",      "EVERY CREATURE YOU FELL GIVES SOUL.", 2 },
 { "SWIFT SOLE",      "RUN FASTER.", 1 },
 { "THIRD WING",      "WITH MOTH WINGS, JUMP ONCE MORE IN THE AIR.", 2 },
 { "TWIN CLOAK",      "THE DUSK CLOAK RECOVERS TWICE AS FAST.", 2 },
 { "SEEKER LAMP",     "HIDDEN WAYS AND WEAK WALLS GLIMMER.", 1 },
 { "WARD SIGIL",      "HEAVY BLOWS TAKE ONLY ONE HEALTH.", 3 },
};

/* the merchant's stock: kind, argument, price */
static const struct { int kind, arg, price; } SHOP[] = {
    { IT_RELIC, RL_MAGNET, 80 }, { IT_RELIC, RL_GLEANER, 150 }, { IT_RELIC, RL_RESOLVE, 220 },
    { IT_SHARD, 0, 300 }, { IT_RELIC, RL_ANVIL, 250 }, { IT_RELIC, RL_MOTH, 400 },
    { IT_RELIC, RL_TWIN, 900 }, { IT_SHARD, 0, 600 }, { IT_ORE, 0, 500 },
    /* added with Act II; bought-bits are saved by position, so only append */
    { IT_RELIC, RL_SEEKER, 350 }, { IT_RELIC, RL_SWIFT, 700 }, { IT_SHARD, 0, 900 },
    { IT_ORE, 0, 900 }, { IT_SHARD, 0, 1400 }, { IT_ORE, 0, 1500 },
};
#define SHOP_N ((int)(sizeof SHOP / sizeof SHOP[0]))
static const int TEMPER_ORE[TEMPER_MAX]  = { 1, 1, 2, 3, 3, 3, 4 };
static const int TEMPER_COST[TEMPER_MAX] = { 80, 200, 400, 650, 900, 1200, 1600 };

#define OWN (G.adventure || G.hero)  /* the journey's upgrades count here and in the Colosseum */
int has(int r) { return OWN && ((G.save.equip >> r) & 1); }
int notch_total(void) { return 3 + G.save.wicks; }
int notch_used(void) {
    int n = 0;
    for (int i = 0; i < RELIC_COUNT; i++) if ((G.save.equip >> i) & 1) n += RELICS[i].cost;
    return n;
}
int stat_maxhp(void)   { return OWN ? HP_MAX + G.save.shards / 4 + (has(RL_HUSK) ? 2 : 0) : HP_MAX; }
int stat_maxsoul(void) { return OWN ? SOUL_MAX + 33 * G.save.vessels : SOUL_MAX; }
int stat_nail(void) {
    int d = 10 + (OWN ? 3 * G.save.temper : 0);
    if (has(RL_LASTLIGHT) && P.hp == 1) d = d * 7 / 4;
    return d;
}
int stat_soulcost(void) { return has(RL_FRUGAL) ? 24 : SOUL_COST; }
int stat_soulgain(void) { return has(RL_DEEPLAMP) ? SOUL_GAIN + 6 : SOUL_GAIN; }
int stat_spell(int base) {
    if (has(RL_BRIGHT)) base = base * 7 / 5;
    if (OWN) base += base * G.save.temper / 8;       /* spells keep pace */
    return base;
}
int stat_airjumps(int abil) { return (abil & AB_DJUMP) ? (has(RL_WING) ? 2 : 1) : 0; }
void stats_apply(void) {
    P.maxhp = stat_maxhp(); P.maxsoul = stat_maxsoul();
    if (P.hp > P.maxhp) P.hp = P.maxhp;
    if (P.soul > P.maxsoul) P.soul = P.maxsoul;
}

void give_cinders(int n, float x, float y) {
    if (!G.adventure) return;
    if (has(RL_GLEANER)) n += n / 2;
    if (has(RL_MAGNET) && x > P.x - 80 && x < P.x + 80) n += 2;
    G.save.cinders += n;
    if (G.save.cinders > 99999) G.save.cinders = 99999;
    fx_burst(x, y, 3 + (n > 20 ? 5 : 0), 0xff50c8ffu, 2.2f);
}

static void apply_item(int kind, int arg) {
    switch (kind) {
    case IT_RELIC:   G.save.owned |= 1u << arg; break;
    case IT_SHARD:   G.save.shards++; break;
    case IT_VESSEL:  G.save.vessels++; break;
    case IT_WICK:    G.save.wicks++; break;
    case IT_ORE:     G.save.ore++; break;
    case IT_CINDERS: G.save.cinders += arg * 10; break;
    }
    stats_apply();
    if (kind == IT_SHARD && G.save.shards % 4 == 0) P.hp = P.maxhp;
    G.save_dirty = 1;
}

void pickup(int kind, int arg) {
    if (kind == IT_ABILITY) { world_grant(arg); return; }
    apply_item(kind, arg);
    G.item_kind = kind; G.item = arg; G.screen = SC_ITEM; G.endt = 0;
}

/* ------------------------------ menus ---------------------------------- */
static void say(const char *m) { G.msg = m; G.msg_t = 110; }
static void leave(void) {
    if (!G.adventure) {                          /* opened from the Colosseum */
        G.hero = 0; G.screen = SC_HALL; G.menu = G.back_menu; G.msg_t = 0; return;
    }
    G.screen = SC_PLAY; G.msg_t = 0; P.charge = 0; P.focus_hold = -1; memset(G.buf, 0, sizeof G.buf);
}

void relics_update(void) {
    if (G.msg_t) G.msg_t--;
    if (G.pressed & BT_UP)    G.menu = (G.menu + RELIC_COUNT - 3) % RELIC_COUNT;
    if (G.pressed & BT_DOWN)  G.menu = (G.menu + 3) % RELIC_COUNT;
    if (G.pressed & BT_LEFT)  G.menu = (G.menu + RELIC_COUNT - 1) % RELIC_COUNT;
    if (G.pressed & BT_RIGHT) G.menu = (G.menu + 1) % RELIC_COUNT;
    if (G.pressed & BT_CROSS) {
        int r = G.menu;
        if (!((G.save.owned >> r) & 1)) say("YOU HAVE NOT FOUND THIS ONE");
        else if ((G.save.equip >> r) & 1) { G.save.equip &= ~(1u << r); G.save_dirty = 1; }
        else if (notch_used() + RELICS[r].cost > notch_total()) say("NOT ENOUGH WICKS FREE");
        else { G.save.equip |= 1u << r; G.save_dirty = 1; }
        stats_apply(); P.hp = P.maxhp;                      /* you are resting */
    }
    if (G.pressed & (BT_CIRCLE | BT_START)) leave();
}

static int shop_sold(int i) {
    if ((G.save.sold >> i) & 1) return 1;
    return SHOP[i].kind == IT_RELIC && ((G.save.owned >> SHOP[i].arg) & 1);
}

void shop_update(void) {
    if (G.msg_t) G.msg_t--;
    int smith = G.screen == SC_SMITH, n = smith ? 1 : SHOP_N;
    if (G.pressed & BT_UP)   G.menu = (G.menu + n - 1) % n;
    if (G.pressed & BT_DOWN) G.menu = (G.menu + 1) % n;
    if (G.pressed & (BT_CIRCLE | BT_START)) { leave(); return; }
    if (!(G.pressed & BT_CROSS)) return;
    if (smith) {
        int lv = G.save.temper;
        if (lv >= TEMPER_MAX) say("THE BLADE CAN TAKE NO MORE");
        else if (G.save.ore < TEMPER_ORE[lv]) say("YOU NEED MORE ORE");
        else if (G.save.cinders < TEMPER_COST[lv]) say("YOU NEED MORE CINDERS");
        else {
            G.save.ore -= TEMPER_ORE[lv]; G.save.cinders -= TEMPER_COST[lv]; G.save.temper++;
            G.save_dirty = 1; G.shake = 8; say("THE BLADE BURNS BRIGHTER");
        }
    } else {
        int i = G.menu;
        if (shop_sold(i)) say("SOLD OUT");
        else if (G.save.cinders < SHOP[i].price) say("YOU NEED MORE CINDERS");
        else {
            G.save.cinders -= SHOP[i].price; G.save.sold |= 1 << i;
            apply_item(SHOP[i].kind, SHOP[i].arg); say("SOLD");
        }
    }
}

static const char *item_name(int kind, int arg) {
    switch (kind) {
    case IT_RELIC: return RELICS[arg].name;
    case IT_SHARD: return "HEART SHARD";
    case IT_VESSEL: return "SOUL VESSEL";
    case IT_WICK: return "SPARE WICK";
    case IT_ORE: return "STAR ORE";
    }
    return "CINDERS";
}

/* small helper: append strings and numbers without stdio */
static char *cat(char *o, const char *s) { while (*s) *o++ = *s++; *o = 0; return o; }

static void wick_bar(int x, int y) {
    int used = notch_used(), total = notch_total();
    for (int i = 0; i < total; i++) {
        rect((float)(x + i * 12), (float)y, 8, 8, RGB(70,74,92));
        if (i < used) rect((float)(x + i * 12 + 1), (float)y + 1, 6, 6, RGB(255,190,90));
    }
}

void draw_relics_screen(void) {
    ox = oy = 0;
    rect(0, 0, SCREEN_W, SCREEN_H, RGB(12,13,22));
    ctext(8, 2, RGB(244,238,226), "RELICS");
    text(24, 28, 1, RGB(170,176,196), "WICKS");
    wick_bar(62, 27);
    for (int i = 0; i < RELIC_COUNT; i++) {
        int x = 12 + (i % 3) * 156, y = 46 + (i / 3) * 18;
        int own = (G.save.owned >> i) & 1, on = (G.save.equip >> i) & 1;
        if (i == G.menu) rect((float)x - 5, (float)y - 4, 153, 15, RGB(48,52,78));
        if (on) rect((float)x, (float)y, 7, 7, RGB(255,190,90));
        else rect((float)x + 2, (float)y + 2, 3, 3, RGB(90,94,116));
        text(x + 13, y, 1, on ? RGB(255,214,150) : own ? RGB(220,224,236) : RGB(92,96,116), own ? RELICS[i].name : "- - -");
        if (own) for (int k = 0; k < RELICS[i].cost; k++) rect((float)(x + 124 + k * 7), (float)y + 1, 5, 5, RGB(190,150,100));
    }
    if ((G.save.owned >> G.menu) & 1) ctext(220, 1, RGB(236,236,244), RELICS[G.menu].line);
    if (G.msg_t) ctext(235, 1, RGB(236,120,96), G.msg);
    ctext(254, 1, RGB(130,136,160), "CROSS: EQUIP OR REMOVE    CIRCLE: BACK");
}

void draw_shop_screen(void) {
    ox = oy = 0;
    rect(0, 0, SCREEN_W, SCREEN_H, RGB(16,13,18));
    char s[64], *o;
    o = cat(s, "CINDERS "); *put_int(o, G.save.cinders, 1) = 0;
    text(330, 12, 1, RGB(255,200,110), s);
    if (G.screen == SC_SMITH) {
        int lv = G.save.temper;
        text(24, 8, 2, RGB(244,238,226), "THE COLD FORGE");
        o = cat(s, "BLADE DAMAGE "); *put_int(o, 10 + 3 * lv, 1) = 0;
        ctext(60, 2, RGB(220,224,236), s);
        o = cat(s, "STAR ORE HELD "); *put_int(o, G.save.ore, 1) = 0;
        ctext(86, 1, RGB(180,200,255), s);
        if (lv < TEMPER_MAX) {
            o = cat(s, "NEXT: DAMAGE "); o = put_int(o, 13 + 3 * lv, 1); *o = 0;
            ctext(120, 2, RGB(255,214,140), s);
            o = cat(s, "COST: "); o = put_int(o, TEMPER_ORE[lv], 1); o = cat(o, " ORE  "); o = put_int(o, TEMPER_COST[lv], 1); cat(o, " CINDERS");
            ctext(146, 1, RGB(236,236,244), s);
            ctext(180, 2, RGB(255,198,112), "> TEMPER THE BLADE");
        } else ctext(130, 2, RGB(255,214,140), "FULLY TEMPERED");
    } else {
        text(24, 8, 2, RGB(244,238,226), "THE PEDLAR");
        int top = G.menu < 4 ? 0 : G.menu > SHOP_N - 6 ? SHOP_N - 9 : G.menu - 4;
        if (top > 0) text(240, 29, 1, RGB(160,140,150), "-");
        if (top + 9 < SHOP_N) text(240, 198, 1, RGB(160,140,150), "+");
        for (int i = top; i < top + 9 && i < SHOP_N; i++) {
            int y = 40 + (i - top) * 18, gone = shop_sold(i);
            if (i == G.menu) rect(20, (float)y - 4, 440, 15, RGB(60,46,52));
            text(30, y, 1, gone ? RGB(100,92,100) : RGB(232,226,230), item_name(SHOP[i].kind, SHOP[i].arg));
            if (gone) text(400, y, 1, RGB(100,92,100), "SOLD");
            else { *put_int(s, SHOP[i].price, 1) = 0; text(400, y, 1, RGB(255,200,110), s); }
        }
        if (SHOP[G.menu].kind == IT_RELIC) ctext(210, 1, RGB(210,206,216), RELICS[SHOP[G.menu].arg].line);
        else if (SHOP[G.menu].kind == IT_SHARD) ctext(210, 1, RGB(210,206,216), "FOUR SHARDS ADD ONE HEALTH.");
        else ctext(210, 1, RGB(210,206,216), "THE SMITH USES IT TO TEMPER YOUR BLADE.");
    }
    if (G.msg_t) ctext(232, 1, RGB(236,150,110), G.msg);
    ctext(254, 1, RGB(130,136,160), "CROSS: BUY    CIRCLE: BACK");
}

void draw_found_screen(void) {
    char s[64], *o;
    ctext(70, 1, RGB(170,176,196), G.item_kind == IT_RELIC ? "RELIC FOUND" : "FOUND");
    ctext(90, 3, RGB(255,214,140), item_name(G.item_kind, G.item));
    switch (G.item_kind) {
    case IT_RELIC:
        ctext(134, 1, RGB(236,236,244), RELICS[G.item].line);
        o = cat(s, "USES "); o = put_int(o, RELICS[G.item].cost, 1); cat(o, " WICKS.  EQUIP AT ANY BENCH.");
        ctext(150, 1, RGB(190,196,216), s); break;
    case IT_SHARD:
        if (G.save.shards % 4 == 0) ctext(140, 2, RGB(244,244,250), "MAXIMUM HEALTH UP");
        else { o = put_int(s, G.save.shards % 4, 1); cat(o, " OF 4 SHARDS FOR MORE HEALTH"); ctext(140, 1, RGB(236,236,244), s); }
        break;
    case IT_VESSEL: ctext(140, 1, RGB(236,236,244), "YOUR LAMP HOLDS MORE SOUL."); break;
    case IT_WICK:   ctext(140, 1, RGB(236,236,244), "YOU CAN EQUIP MORE RELICS."); break;
    case IT_ORE:    ctext(140, 1, RGB(236,236,244), "BRING IT TO THE COLD FORGE IN THE FOUNDRY."); break;
    case IT_CINDERS: o = put_int(s, G.item * 10, 1); cat(o, " CINDERS"); ctext(140, 2, RGB(255,200,110), s); break;
    }
}
