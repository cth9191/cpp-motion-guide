#include "film.hpp"

// ============================================================================
// BOUTIQUE J1 — Scène 1 (50ème rose) — motion guide / préviz
// D'après le scénario :
//   INT. BOUTIQUE DE FLEURS — JOUR 1 (MARDI)
//   Plan large + travelling vers les deux étagères presque vides.
//   Coucou suisse au mur (14h17). Bouquet de roses sur le comptoir.
//   Paul-Henri immobile derrière le comptoir. Le facteur entre, remet un
//   recommandé, repart. Paul-Henri regarde l'enveloppe (BNP), la jette contre
//   le mur ; elle glisse et atterrit sur le téléphone. Il regarde le coucou.
// ============================================================================

static const C FLOOR_C    = 0xd8ccb9;
static const C WALL_C     = 0xd9b9b4;
static const C WOOD_DARK  = 0x4b3024;
static const C WOOD_MID   = 0x6b4a36;
static const C SHELF_C    = 0x5a3d2d;
static const C SKIN       = 0xe3b896;
static const C SKIN_2     = 0xd9aa86;
static const C HAIR_P     = 0x6a5d52;
static const C SHIRT_P    = 0xeee8d8;
static const C TROUSER_P  = 0x6b4a36;
static const C SHOE_C     = 0x2d2622;
static const C NAVY       = 0x28364f;
static const C NAVY_DARK  = 0x1c2638;
static const C YELLOW     = 0xd9a63a;
static const C WHITE_PAPER= 0xf4f0e4;
static const C RED_ROSE   = 0xb92738;
static const C RED_ROSE2  = 0xd34655;
static const C RED_ROSE3  = 0x8f1f2c;
static const C GREEN_LEAF = 0x3f6a3e;
static const C GREEN_DARK = 0x2e5233;
static const C ZINC       = 0x8f9797;
static const C PHONE_DARK = 0x2c3035;
static const C PHONE_DARK2= 0x1f2327;
static const C CREAM_CLOCK= 0xf1ead8;
static const C BRASS      = 0xa8873f;
static const C ROOF_COL   = 0x3b271c;

static const V PAUL_POS{0.0, 0.0, -2.55};
static const V POST_START{2.72, 0.0, -3.02};
static const V POST_COUNTER{0.85, 0.0, -1.62};
static const double PAUL_YAW = 0.0;

// ---------------------------------------------------------------------------
// Helpers géométriques / animation
// ---------------------------------------------------------------------------
static double yaw_to(V from, V to) {
    double dx = to.x - from.x, dz = to.z - from.z;
    if (fabs(dx) + fabs(dz) < 1e-6) return 0.0;
    return atan2(dx, dz);
}
static V lerpV(V a, V b, double t) { return mix(a, b, t); }
static double clamp01(double x) { return sat(x); }
static V paul_hand_local(double reach) {
    // main droite (côté +X écran) tendue vers l'avant (+Z local) quand reach->1
    return V{0.26, 1.10 + 0.04 * reach, 0.05 + 0.35 * reach};
}
static V post_hand_local(double reach) {
    return V{0.25, 1.12 + 0.03 * reach, 0.06 + 0.32 * reach};
}

// ---------------------------------------------------------------------------
// Personnages stylisés (primitives)
// ---------------------------------------------------------------------------
static void draw_paul(Scene& s, double head_yaw, double reach) {
    Frame f{PAUL_POS, ry(PAUL_YAW)};
    s.group = LEAD;
    // jambes / chaussures (souvent masquées par le comptoir)
    s.box(f, {-0.10, 0.45, 0}, {0.15, 0.90, 0.18}, TROUSER_P);
    s.box(f, { 0.10, 0.45, 0}, {0.15, 0.90, 0.18}, TROUSER_P);
    s.box(f, {-0.10, 0.045, 0.04}, {0.16, 0.09, 0.25}, SHOE_C);
    s.box(f, { 0.10, 0.045, 0.04}, {0.16, 0.09, 0.25}, SHOE_C);
    // torse chemise sans cravate
    s.box(f, {0, 1.13, 0}, {0.42, 0.56, 0.23}, SHIRT_P);
    // col / plastron
    s.box(f, {0, 1.41, 0.11}, {0.16, 0.06, 0.03}, 0xd8d0bd);
    // bras gauche
    s.box(f, {-0.27, 1.08, 0.00}, {0.11, 0.48, 0.13}, SHIRT_P);
    s.ball(f, {-0.27, 0.82, 0.00}, {0.055, 0.055, 0.055}, SKIN, {}, 10);
    // bras droit (tendu vers l'avant si reach)
    if (reach > 0.05) {
        double zc = 0.03 + 0.20 * reach;
        s.box(f, {0.27, 1.14, zc}, {0.11, 0.12, 0.46}, SHIRT_P);
        V hp = paul_hand_local(reach);
        s.ball(f, hp, {0.055, 0.055, 0.055}, SKIN, {}, 10);
    } else {
        s.box(f, {0.27, 1.08, 0.00}, {0.11, 0.48, 0.13}, SHIRT_P);
        s.ball(f, {0.27, 0.82, 0.00}, {0.055, 0.055, 0.055}, SKIN, {}, 10);
    }
    // tête (rotation locale pour regarder le coucou / l'enveloppe)
    Frame hf = f.at({0, 1.56, 0}, ry(head_yaw));
    s.box(hf, {0, -0.04, 0}, {0.11, 0.12, 0.11}, SKIN_2);
    s.ball(hf, {0, 0.04, 0}, {0.145, 0.17, 0.15}, SKIN, {}, 14);
    // cheveux (calotte + arrière)
    s.box(hf, {0, 0.14, -0.02}, {0.27, 0.08, 0.24}, HAIR_P);
    s.box(hf, {0, 0.06, -0.12}, {0.26, 0.18, 0.07}, HAIR_P);
    // nez + yeux
    s.box(hf, {0, 0.02, 0.145}, {0.035, 0.05, 0.04}, SKIN_2);
    s.box(hf, {-0.052, 0.055, 0.135}, {0.022, 0.014, 0.012}, 0x2a2320);
    s.box(hf, { 0.052, 0.055, 0.135}, {0.022, 0.014, 0.012}, 0x2a2320);
}

static void draw_facteur(Scene& s, V pos, double yaw, double reach, bool visible) {
    if (!visible) return;
    Frame f{pos, ry(yaw)};
    s.group = SECOND;
    // jambes
    s.box(f, {-0.09, 0.43, 0}, {0.15, 0.86, 0.17}, NAVY_DARK);
    s.box(f, { 0.09, 0.43, 0}, {0.15, 0.86, 0.17}, NAVY_DARK);
    s.box(f, {-0.09, 0.045, 0.04}, {0.16, 0.09, 0.24}, SHOE_C);
    s.box(f, { 0.09, 0.045, 0.04}, {0.16, 0.09, 0.24}, SHOE_C);
    // veste bleu facteur
    s.box(f, {0, 1.10, 0}, {0.42, 0.54, 0.24}, NAVY);
    s.box(f, {0, 1.30, 0.115}, {0.30, 0.12, 0.02}, NAVY_DARK);
    // sacoche
    s.box(f, {-0.27, 1.02, 0.02}, {0.14, 0.30, 0.30}, 0x5a3b27);
    s.box(f, {-0.27, 1.18, 0.03}, {0.15, 0.05, 0.31}, 0x3f2a1c);
    // bras gauche
    s.box(f, {-0.25, 1.07, 0.00}, {0.11, 0.46, 0.13}, NAVY);
    s.ball(f, {-0.25, 0.82, 0.00}, {0.05, 0.05, 0.05}, SKIN, {}, 10);
    // bras droit + enveloppe
    if (reach > 0.05) {
        s.box(f, {0.25, 1.12, 0.03 + 0.19 * reach}, {0.11, 0.11, 0.42}, NAVY);
        V hp = post_hand_local(reach);
        s.ball(f, hp, {0.05, 0.05, 0.05}, SKIN, {}, 10);
    } else {
        s.box(f, {0.25, 1.07, 0.00}, {0.11, 0.46, 0.13}, NAVY);
        s.ball(f, {0.25, 0.82, 0.00}, {0.05, 0.05, 0.05}, SKIN, {}, 10);
    }
    // tête + casquette
    Frame hf = f.at({0, 1.52, 0});
    s.box(hf, {0, -0.03, 0}, {0.10, 0.10, 0.10}, SKIN_2);
    s.ball(hf, {0, 0.04, 0}, {0.13, 0.15, 0.13}, SKIN, {}, 12);
    s.box(hf, {0, 0.145, 0}, {0.29, 0.07, 0.27}, NAVY_DARK);
    s.box(hf, {0, 0.115, 0.16}, {0.28, 0.025, 0.13}, NAVY_DARK);
    s.box(hf, {-0.047, 0.045, 0.12}, {0.02, 0.012, 0.01}, 0x2a2320);
    s.box(hf, { 0.047, 0.045, 0.12}, {0.02, 0.012, 0.01}, 0x2a2320);
    s.box(hf, {0, 0.005, 0.12}, {0.035, 0.035, 0.035}, SKIN_2);
}

static void draw_envelope(Scene& s, V pos, Basis rot) {
    s.group = PROP;
    Frame f{pos, rot};
    s.box(f, {0, 0, 0}, {0.185, 0.018, 0.125}, WHITE_PAPER);
    // timbre + adresse (face supérieure)
    s.box(f, {-0.055, 0.012, -0.035}, {0.035, 0.005, 0.028}, 0xb63a3a);
    s.box(f, {0.015, 0.010, -0.015}, {0.075, 0.004, 0.010}, 0x9aa0a6);
    s.box(f, {0.015, 0.010, 0.005}, {0.055, 0.004, 0.008}, 0x9aa0a6);
}

// ---------------------------------------------------------------------------
// Décor boutique
// ---------------------------------------------------------------------------
static void draw_bouquet(Scene& s) {
    s.group = PROP;
    V base{-0.45, 0.90, -2.05};
    // vase zinc
    s.tube(base, base + V{0, 0.20, 0}, 0.065, 0.082, ZINC, 12);
    // tiges / feuilles
    for (int i = 0; i < 5; ++i) {
        double a = i * 1.256;
        V p1 = base + V{cos(a) * 0.07, 0.22, sin(a) * 0.07};
        V p2 = base + V{cos(a) * 0.15, 0.32, sin(a) * 0.15};
        s.beam(Frame{}, p1, p2, 0.006, 0.005, GREEN_DARK, 5);
    }
    // feuilles
    s.box(Frame{}, base + V{-0.12, 0.30, -0.05}, {0.14, 0.012, 0.07}, GREEN_LEAF, rz(0.4));
    s.box(Frame{}, base + V{ 0.12, 0.29,  0.03}, {0.14, 0.012, 0.07}, GREEN_LEAF, rz(-0.5));
    s.box(Frame{}, base + V{ 0.00, 0.31,  0.12}, {0.13, 0.012, 0.07}, GREEN_LEAF, rz(0.15));
    // roses (boule de fleurs)
    struct R { double x, y, z, r; C c; };
    const R roses[] = {
        { 0.00, 0.415, 0.00, 0.065, RED_ROSE},
        { 0.085, 0.385, 0.020, 0.060, RED_ROSE2},
        {-0.085, 0.385, 0.010, 0.060, RED_ROSE3},
        { 0.010, 0.380, 0.085, 0.056, RED_ROSE2},
        { 0.000, 0.385,-0.075, 0.056, RED_ROSE},
        { 0.060, 0.345,-0.050, 0.052, RED_ROSE3},
        {-0.060, 0.345, 0.055, 0.052, RED_ROSE2},
        { 0.105, 0.335,-0.005, 0.050, RED_ROSE},
        {-0.105, 0.335,-0.020, 0.050, RED_ROSE2},
        { 0.000, 0.455,-0.010, 0.055, RED_ROSE2},
    };
    for (const auto& r : roses)
        s.ball(Frame{}, base + V{r.x, r.y, r.z}, {r.r, r.r, r.r}, r.c, {}, 12);
}

static void draw_phone(Scene& s) {
    s.group = PROP;
    V c{0.25, 0.90, -2.12};
    // base
    s.box(Frame{}, c + V{0, 0.045, 0}, {0.21, 0.09, 0.16}, PHONE_DARK);
    // cadran sur le dessus
    s.tube(c + V{0, 0.092, -0.005}, c + V{0, 0.112, -0.005}, 0.055, 0.055, CREAM_CLOCK, 14);
    s.tube(c + V{0, 0.112, -0.005}, c + V{0, 0.118, -0.005}, 0.032, 0.032, 0x8f8a7d, 12);
    // combiné à l'avant
    s.box(Frame{}, c + V{0, 0.145, 0.075}, {0.23, 0.055, 0.06}, PHONE_DARK2);
    s.box(Frame{}, c + V{-0.085, 0.145, 0.075}, {0.06, 0.07, 0.08}, PHONE_DARK);
    s.box(Frame{}, c + V{ 0.085, 0.145, 0.075}, {0.06, 0.07, 0.08}, PHONE_DARK);
    // cordon
    s.tube(c + V{0.11, 0.10, 0.06}, c + V{0.16, 0.06, 0.02}, 0.012, 0.012, 0x8d8d8d, 6);
    s.tube(c + V{0.16, 0.06, 0.02}, c + V{0.14, 0.03, -0.05}, 0.012, 0.012, 0x8d8d8d, 6);
}

static void draw_magazine(Scene& s) {
    s.group = PROP;
    V c{0.75, 0.90, -2.05};
    s.box(Frame{}, c + V{0, 0.012, 0}, {0.34, 0.024, 0.25}, 0xece6d9);
    s.box(Frame{}, c + V{-0.03, 0.026, 0.00}, {0.17, 0.006, 0.13}, 0xb92738);
    s.box(Frame{}, c + V{-0.03, 0.031, -0.015}, {0.06, 0.004, 0.06}, RED_ROSE2);
    s.box(Frame{}, c + V{-0.03, 0.031, 0.020}, {0.11, 0.004, 0.03}, GREEN_LEAF);
    s.box(Frame{}, c + V{0.105, 0.026, 0.00}, {0.018, 0.004, 0.15}, 0x55524d);
    s.box(Frame{}, c + V{0.115, 0.026, 0.00}, {0.012, 0.004, 0.15}, 0x55524d);
}

static void draw_coucou(Scene& s, double swing, double hand_angle) {
    s.group = SET;
    double cx = 1.6, cz = -2.90;
    // boîtier chalet
    s.box(Frame{}, {cx, 1.74, cz}, {0.30, 0.34, 0.10}, WOOD_DARK);
    s.box(Frame{}, {cx, 1.94, cz + 0.01}, {0.36, 0.05, 0.15}, ROOF_COL);
    s.box(Frame{}, {cx, 1.985, cz + 0.01}, {0.24, 0.04, 0.13}, ROOF_COL);
    // porte + oiseau
    s.box(Frame{}, {cx, 1.90, cz + 0.055}, {0.075, 0.06, 0.015}, 0x1c130e);
    s.box(Frame{}, {cx, 1.90, cz + 0.065}, {0.028, 0.022, 0.010}, YELLOW);
    // cadran + aiguilles
    s.tube({cx, 1.80, cz + 0.04}, {cx, 1.80, cz + 0.085}, 0.088, 0.088, 0x2b1b12, 20);
    s.tube({cx, 1.80, cz + 0.08}, {cx, 1.80, cz + 0.098}, 0.074, 0.074, CREAM_CLOCK, 20);
    Frame clockF{V{cx, 1.80, cz + 0.10}, rz(hand_angle)};
    s.box(clockF, {0, 0.032, 0}, {0.010, 0.070, 0.008}, 0x1b1714);
    s.box(clockF, {0.022, 0.012, 0}, {0.008, 0.048, 0.008}, 0x1b1714, rz(1.05));
    s.ball(Frame{}, {cx, 1.80, cz + 0.105}, {0.012, 0.012, 0.008}, 0x1b1714, {}, 8);
    // balancier + poids
    Frame pendF{V{cx, 1.57, cz + 0.04}, rz(swing)};
    s.box(pendF, {0, -0.11, 0}, {0.014, 0.22, 0.014}, BRASS);
    s.ball(pendF, {0, -0.23, 0}, {0.042, 0.042, 0.042}, BRASS, {}, 12);
    s.box(Frame{}, {cx - 0.085, 1.47, cz + 0.03}, {0.040, 0.10, 0.040}, BRASS);
    s.box(Frame{}, {cx + 0.085, 1.47, cz + 0.03}, {0.040, 0.10, 0.040}, BRASS);
    s.box(Frame{}, {cx - 0.085, 1.58, cz + 0.03}, {0.008, 0.12, 0.008}, BRASS);
    s.box(Frame{}, {cx + 0.085, 1.58, cz + 0.03}, {0.008, 0.12, 0.008}, BRASS);
}

static void draw_bell(Scene& s, double swing) {
    s.group = SET;
    Frame f{V{2.70 + sin(swing) * 0.025, 2.06, -2.80}, rz(swing)};
    s.box(f, {0, -0.04, 0}, {0.02, 0.02, 0.02}, 0x8a6a32);
    s.ball(f, {0, -0.09, 0}, {0.045, 0.055, 0.045}, YELLOW, {}, 10);
}

static void draw_shop(Scene& s, double bell_swing, double coucou_swing, double coucou_hand) {
    // ambiance lumière douce du jour
    s.low  = {244, 237, 217};   // 0xf4edd9 beige chaud
    s.high = {188, 213, 230};   // 0xbcd5e6 bleu clair
    s.sun  = V{0.52, 0.83, 0.45};
    s.farFog = 40;

    // sol
    s.group = GROUND;
    s.box(Frame{}, {0, -0.05, -0.8}, {8.6, 0.10, 7.2}, FLOOR_C);
    // tapis / zone comptoir
    s.box(Frame{}, {0, 0.002, -2.15}, {2.6, 0.008, 0.9}, 0xcbbba6);

    // murs
    s.group = SET;
    // mur du fond en 3 morceaux pour la porte à droite (x 2.22..3.18)
    s.box(Frame{}, {-0.99, 1.35, -2.98}, {6.42, 2.70, 0.10}, WALL_C);
    s.box(Frame{}, { 3.69, 1.35, -2.98}, {1.02, 2.70, 0.10}, WALL_C);
    s.box(Frame{}, { 2.70, 2.42, -2.98}, {0.96, 0.56, 0.10}, WALL_C);
    // cadre de porte
    s.box(Frame{}, {2.22, 1.08, -2.93}, {0.07, 2.16, 0.16}, WOOD_DARK);
    s.box(Frame{}, {3.18, 1.08, -2.93}, {0.07, 2.16, 0.16}, WOOD_DARK);
    s.box(Frame{}, {2.70, 2.13, -2.93}, {1.03, 0.07, 0.16}, WOOD_DARK);
    // ouverture sombre
    s.box(Frame{}, {2.70, 1.05, -3.16}, {0.90, 2.10, 0.05}, 0x3b3f48);
    // clochette au-dessus de la porte
    draw_bell(s, bell_swing);

    // murs latéraux (simples)
    s.box(Frame{}, {-4.35, 1.35, -1.2}, {0.10, 2.70, 3.8}, 0xd2b2ad);
    s.box(Frame{}, { 4.35, 1.35, -1.2}, {0.10, 2.70, 3.8}, 0xd2b2ad);

    // étagères murales presque vides
    s.box(Frame{}, {-2.60, 1.35, -2.83}, {1.15, 0.055, 0.28}, SHELF_C);
    s.box(Frame{}, { 2.60, 1.35, -2.83}, {1.15, 0.055, 0.28}, SHELF_C);
    // petit pot oublié sur l'étagère droite
    s.box(Frame{}, {2.75, 1.445, -2.83}, {0.07, 0.13, 0.07}, 0x9aa3a3);
    // équerres discrètes
    s.box(Frame{}, {-2.60, 1.27, -2.93}, {0.96, 0.10, 0.08}, WOOD_MID);
    s.box(Frame{}, { 2.60, 1.27, -2.93}, {0.96, 0.10, 0.08}, WOOD_MID);

    // coucou suisse
    draw_coucou(s, coucou_swing, coucou_hand);

    // comptoir central
    s.group = SET;
    s.box(Frame{}, {0, 0.45, -2.20}, {2.00, 0.90, 0.50}, WOOD_DARK);
    s.box(Frame{}, {0, 0.925, -2.20}, {2.08, 0.055, 0.56}, WOOD_MID);
    // rainure décorative façade
    s.box(Frame{}, {0, 0.58, -1.945}, {1.70, 0.035, 0.02}, 0x3a251b);

    // objets sur le comptoir
    draw_bouquet(s);
    draw_phone(s);
    draw_magazine(s);
}

// ---------------------------------------------------------------------------
// Shots
// ---------------------------------------------------------------------------
static void shot_boutique(Scene& s, Beat& t) {
    double u = smooth(0, 1, t.u);
    V cam = mix(V{1.20, 2.20, 4.20}, V{0.00, 1.85, 2.50}, u);
    V look = mix(V{0.00, 1.05, -2.20}, V{0.00, 1.35, -2.85}, u);
    s.camera(cam, look, mix(32.0, 38.0, u));
    draw_shop(s, 0.0, sin(t.seconds * 2.4) * 0.10, 0.35 + t.seconds * 0.05);
    draw_paul(s, 0.0, 0.0);
}

static void shot_facteur(Scene& s, Beat& t) {
    double tt = t.time; // 0..5
    V cam = mix(V{1.15, 1.85, 3.10}, V{0.85, 1.72, 2.65}, smooth(0, 1, t.u));
    V look = mix(V{0.95, 1.15, -2.05}, V{0.70, 1.20, -2.15}, smooth(0, 1, t.u));
    s.camera(cam, look, 38.0);

    double bell = (tt < 0.55) ? sin(tt * 26.0) * 0.18 * (1.0 - tt / 0.55) : 0.0;
    draw_shop(s, bell, sin(tt * 2.4) * 0.10, 1.05);

    // Paul-Henri : tend la main pour prendre l'enveloppe
    double reach_paul = smooth(2.05, 2.45, tt) * (1.0 - smooth(2.95, 3.25, tt));
    draw_paul(s, 0.0, reach_paul);

    // Facteur : entrée -> comptoir -> demi-tour -> sortie
    double walk_in = smooth(0.05, 1.75, tt);
    double walk_out = smooth(3.10, 4.85, tt);
    V p_pos = lerpV(POST_START, POST_COUNTER, walk_in);
    bool exiting = tt > 3.05;
    if (exiting) p_pos = lerpV(POST_COUNTER, POST_START, walk_out);

    double yaw_in = yaw_to(POST_START, POST_COUNTER);
    double yaw_at_paul = yaw_to(POST_COUNTER, PAUL_POS);
    double yaw_out = yaw_to(POST_COUNTER, POST_START);
    double yaw;
    if (tt < 1.75) {
        yaw = yaw_in;
    } else if (tt < 2.15) {
        yaw = mix(yaw_in, yaw_at_paul, smooth(1.75, 2.15, tt));
    } else if (tt < 3.05) {
        yaw = yaw_at_paul;
    } else if (tt < 3.45) {
        // rotation la plus courte : yaw_at_paul (~ -2.41) -> yaw_out (~ 2.19) via -4.10
        double target = yaw_out - 2.0 * pi;
        yaw = mix(yaw_at_paul, target, smooth(3.05, 3.45, tt));
    } else {
        yaw = yaw_out - 2.0 * pi;
    }
    bool post_visible = tt < 4.92;
    double reach_post = 0.0;
    if (tt > 1.95) reach_post = smooth(1.95, 2.30, tt) * (1.0 - smooth(2.85, 3.15, tt));
    draw_facteur(s, p_pos, yaw, reach_post, post_visible);

    // Enveloppe : dans la main du facteur -> passage à Paul-Henri
    V hand_post = Frame{p_pos, ry(yaw)}(post_hand_local(reach_post) + V{0, 0, 0.06});
    V hand_paul = Frame{PAUL_POS, ry(PAUL_YAW)}(paul_hand_local(reach_paul) + V{0, 0, 0.05});
    double transfer = smooth(2.35, 2.75, tt);
    V env_pos = lerpV(hand_post, hand_paul, transfer);
    env_pos.y += sin(transfer * pi) * 0.04;
    Basis env_rot = ry(yaw_at_paul) * rx(-pi * 0.5);
    if (tt < 2.35) env_rot = ry(yaw) * rx(-pi * 0.5);
    draw_envelope(s, env_pos, env_rot);
}

static void shot_enveloppe(Scene& s, Beat& t) {
    double tt = t.time; // 0..5
    double u = smooth(0, 1, t.u);
    V cam = mix(V{1.15, 1.85, 1.55}, V{0.90, 1.75, 1.05}, u);
    V look = mix(V{0.55, 1.35, -2.40}, V{0.45, 1.30, -2.35}, u);
    s.camera(cam, look, mix(38.0, 42.0, u));
    draw_shop(s, 0.0, sin(tt * 2.4) * 0.10, 1.05 + tt * 0.05);

    // Paul-Henri : lit, lance, puis regarde le coucou
    double reach = 0.55;
    if (tt < 1.25) reach = 0.55;
    else if (tt < 1.55) reach = mix(0.55, 0.18, smooth(1.25, 1.55, tt)); // armé
    else if (tt < 1.85) reach = mix(0.18, 1.0, smooth(1.55, 1.85, tt));  // jet
    else reach = mix(1.0, 0.0, smooth(2.0, 2.4, tt));
    double head_yaw = 0.0;
    if (tt > 2.35) head_yaw = mix(0.0, 1.45, smooth(2.35, 3.15, tt));
    draw_paul(s, head_yaw, reach);

    // trajectoire enveloppe
    V hand = Frame{PAUL_POS, ry(PAUL_YAW)}(paul_hand_local(tt < 2.0 ? 0.55 : 1.0) + V{0, 0, 0.05});
    V wall_pt{-0.85, 1.62, -2.88};
    V phone_pt{0.25, 1.035, -2.16};
    V env_pos;
    Basis env_rot = ry(0.0) * rx(-pi * 0.5);
    if (tt < 1.55) {
        // lecture au-dessus du comptoir
        env_pos = Frame{PAUL_POS, ry(PAUL_YAW)}(V{0.22, 1.27, 0.22});
        env_rot = ry(0) * rx(-pi * 0.5);
    } else if (tt < 2.15) {
        // vol vers le mur
        double f = smooth(1.55, 2.15, tt);
        env_pos = lerpV(hand, wall_pt, f);
        env_pos.y += sin(f * pi) * 0.16;
        env_rot = rx(-pi * 0.5) * rz(f * 2.2);
    } else if (tt < 2.95) {
        // glissade mur -> téléphone
        double f = smooth(2.15, 2.95, tt);
        env_pos = lerpV(wall_pt, phone_pt, f);
        env_pos.y += sin(f * pi) * 0.06;
        env_pos.z -= sin(f * pi) * 0.08;
        env_rot = rz((1.0 - f) * 2.2 + f * 0.18) * rx(-pi * 0.5 * (1.0 - f));
    } else {
        env_pos = phone_pt;
        env_rot = rz(0.18);
    }
    draw_envelope(s, env_pos, env_rot);
}

static void shot_coucou(Scene& s, Beat& t) {
    double u = smooth(0, 1, t.u);
    V cam = mix(V{1.60, 1.98, -0.15}, V{1.60, 1.93, -0.72}, u);
    s.camera(cam, V{1.60, 1.80, -2.86}, mix(82.0, 92.0, u));
    draw_shop(s, 0.0, sin(t.seconds * 3.2) * 0.14, 1.45);
    draw_paul(s, 1.45, 0.0);
}

void stage(Scene& s, Beat& t) {
    if (t.shot == 0) shot_boutique(s, t);
    else if (t.shot == 1) shot_facteur(s, t);
    else if (t.shot == 2) shot_enveloppe(s, t);
    else shot_coucou(s, t);
}

const Film film{24, {
    {"Boutique - travelling etageres", 96, stage},   // 4 s
    {"Facteur - recommande",          120, stage},   // 5 s
    {"Enveloppe - telephone",         120, stage},   // 5 s
    {"Coucou - tic-tac",               48, stage},   // 2 s
}};
