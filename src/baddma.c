/* Copyright (c) 2026 Atarinside.com - GPL v2 ou ultérieure / GPL v2 or later (voir/see LICENSE) */
/* ======================================================================
   BADDMA - interface GEM / GEM interface
   Programme (.PRG) ou accessoire de bureau (.ACC) : même fichier.
   ====================================================================== */
typedef short W; typedef unsigned short UW; typedef unsigned long UL;
#define VERSION "2.7"
#define NACC    40L             /* accès par série, comme dans tests.S */
#ifndef CONSEIL
#define CONSEIL 7200L           /* surveillance : sans limite, 2 heures conseillées */
#endif

/* ---- moteur de test (TESTS.S) ---------------------------------------- */
extern void t_info(void), t_puce(void), t_pilote(void), t_temps(void);
extern struct { W mch, mste, fr, buf; UL r[4], h[4]; UL cum, t0, now; UL sav, ctl;
  UL dl, dw; void *mem; UL otr; W drv, rec; UL ids[6]; UL nea[2]; UL pca; W nser; } vars;

/* ---- AES / VDI --------------------------------------------------------- */
W contrl[12], intin[132], ptsin[32], intout[128], ptsout[32];
W ctl_a[5], glob[16], ain[16], aout[16]; void *adin[4], *adout[2];
void *aespb[6] = { ctl_a, glob, ain, aout, adin, adout };
void *vdipb[5] = { contrl, intin, ptsin, intout, ptsout };
extern void aes_call(void), vdi_call(void);
static W aes(int op, int ni, int no, int na) {
  ctl_a[0] = op; ctl_a[1] = ni; ctl_a[2] = no; ctl_a[3] = na; ctl_a[4] = 0; aes_call(); return aout[0]; }
static W vh;
static void vdi(int op, int np, int ni, int sub) {
  contrl[0] = op; contrl[1] = np; contrl[3] = ni; contrl[5] = sub; contrl[6] = vh; vdi_call(); }

static W wind_get(W h, W f, W *a) { int i; W r; ain[0] = h; ain[1] = f; r = aes(104, 2, 5, 0);
  for (i = 0; i < 4; i++) a[i] = aout[i + 1]; return r; }
static void wind_set(W h, W f, W a, W b, W c, W d) {
  ain[0] = h; ain[1] = f; ain[2] = a; ain[3] = b; ain[4] = c; ain[5] = d; aes(105, 6, 1, 0); }
static void wind_calc(W t, W k, W *i4, W *o4) { int i; ain[0] = t; ain[1] = k;
  for (i = 0; i < 4; i++) ain[i + 2] = i4[i]; aes(108, 6, 5, 0); for (i = 0; i < 4; i++) o4[i] = aout[i + 1]; }
static void souris(W f) { ain[0] = f; adin[0] = 0; aes(78, 1, 1, 1); }
static void maj(W f) { ain[0] = f; aes(107, 1, 1, 0); }

/* ---- textes ------------------------------------------------------------ */
static W fr;                                    /* 1 = français */
#define T(f, e) (fr ? (f) : (e))
static int len(const char *s) { int n = 0; while (s[n]) n++; return n; }
static char tmp[200];
static char *mets(char *d, const char *s) { while (*s) *d++ = *s++; *d = 0; return d; }
static char *nombre(char *d, UL v) { char b[12]; int i = 0; do b[i++] = '0' + v % 10; while (v /= 10);
  while (i) *d++ = b[--i]; *d = 0; return d; }

static char *duree(char *d, UL s) { UW h = s / 3600, m = s / 60 % 60, r = s % 60;   /* 1 h 05 min 12 s */
  if (h) { d = nombre(d, h); d = mets(d, " h "); if (m < 10) *d++ = '0'; }
  if (h || m) { d = nombre(d, m); d = mets(d, " min "); if (r < 10) *d++ = '0'; }
  d = nombre(d, r); return mets(d, " s"); }

#define NPAGE 6
static const char *const aide_t[2][NPAGE] = {
 { "What is BADDMA for?", "How do I use it?", "What does the result mean?", "What if I have the fault?", "Could it be something else?", "Credits" },
 { "À quoi sert BADDMA ?", "Comment faire ?", "Que veut dire le résultat ?", "Que faire si j'ai le défaut ?", "Et si c'est autre chose ?", "Crédits" } };
static const char *const aide[2][NPAGE] = { {
 "On some STE, a slow chip can lose data while writing to the hard disk. This is the \"bad DMA\". No documented case on the Mega STE.\n\n"
 "BADDMA answers two questions:\n1. Does your chip have the fault?\n2. Can your driver trigger it?\n\n"
 "It takes both to lose data.\n\nBADDMA writes no data to your hard disks or floppies.",
 "1. Click Test. It takes a few seconds.\n\n"
 "2. No fault seen? Click Watch and leave the machine on. The fault can take more than 30 minutes to show up: 2 hours are advised.\n\n"
 "3. Read \"In short\": it tells you what to do.\n\nTip: named BADDMA.ACC in the root of C:, it watches while you use the desktop.",
 "CHIP\nFault found: old DMA chip, too slow on this machine.\nNo fault seen: recent chip, or an old one which still copes.\n\n"
 "DRIVER\nAt risk: it uses 32 bit accesses, which trigger the fault.\nSafe: it uses 16 bit accesses.\nNot concerned: this drive does not use the ACSI port.",
 "Stop writing to the disk while the driver is at risk. Then choose one:\n\n"
 "- EmuTOS newer than 1.4 (free)\n- HDACSIST (free, PC partitions)\n- the patched ICD Pro (AtariAge)\n- HDDriver with DMA Bliss\n- a C398739 chip, or a DMA Changer\n\n"
 "Then run the test again: the driver must be \"safe\".",
 "BADDMA only looks for this fault.\n\n"
 "Even with no fault seen here, there is still about a 10% risk of DMA errors caused by another problem:\n"
 "- tired power supply\n- cable or bad contact\n- failing board or disk\n- motherboard resistors\n\n"
 "This figure is an estimate, not a measurement.\n\nAlways keep a copy of your data.",
 "BADDMA " VERSION " - December 2026\n(c) 2026 Atarinside.com, GPL v2\nMade with the help of Claude\n\n"
 "Cause found by Christian Zietz\nDriver test idea: STEDMA, by exxos\nReal STE figures: Reylan (NeoN)\n\n"
 "Fixes listed in this help:\nEmuTOS, by the EmuTOS team\nHDACSIST, by Ninjabuffy and Orion_\nDMA Bliss, by mikro and Nerve\nICD Pro patch, by CyranoJ\nDMA Changer, by Robert (12MHz)" }, {
 "Sur certains STE, une puce trop lente peut perdre des données en écrivant sur le disque dur : c'est le « bad DMA ». Aucun cas documenté sur Mega STE.\n\n"
 "BADDMA répond à deux questions :\n1. Ta puce a-t-elle ce défaut ?\n2. Ton pilote le déclenche-t-il ?\n\n"
 "Il faut les deux pour perdre des données.\n\nBADDMA n'écrit aucune donnée sur tes disques ni tes disquettes.",
 "1. Clique sur Tester. Cela prend quelques secondes.\n\n"
 "2. Aucun défaut vu ? Clique sur Surveiller et laisse la machine allumée. Le défaut peut attendre plus de 30 minutes : 2 heures sont conseillées.\n\n"
 "3. Lis « En clair » : il te dit quoi faire.\n\nAstuce : nommé BADDMA.ACC à la racine de C:, il surveille pendant que tu te sers du bureau.",
 "LA PUCE\nDéfaut présent : ancienne puce DMA, trop lente sur cette machine.\nAucun défaut vu : puce récente, ou ancienne qui passe encore.\n\n"
 "LE PILOTE\nÀ risque : ses accès 32 bits déclenchent le défaut.\nSans risque : il fait des accès 16 bits.\nPas concerné : ce lecteur ne passe pas par le port ACSI.",
 "N'écris plus sur le disque tant que le pilote est à risque. Puis, au choix :\n\n"
 "- EmuTOS plus récent que 1.4 (gratuit)\n- HDACSIST (gratuit, partitions PC)\n- ICD Pro corrigé (AtariAge)\n- HDDriver avec DMA Bliss\n- une puce C398739 ou un DMA Changer\n\n"
 "Refais ensuite le test : le pilote doit être « sans risque ».",
 "BADDMA ne cherche que ce défaut.\n\n"
 "Même sans défaut vu ici, il reste environ 10 % de risque d'erreurs DMA dues à un autre problème :\n"
 "- alimentation fatiguée\n- câble ou mauvais contact\n- carte ou disque en fin de vie\n- résistances de la carte mère\n\n"
 "Ce chiffre est une estimation, pas une mesure.\n\nGarde toujours une copie de tes données.",
 "BADDMA " VERSION " - décembre 2026\n(c) 2026 Atarinside.com, GPL v2\nCréé avec l'aide de Claude\n\n"
 "Cause trouvée par Christian Zietz\nIdée de tester le pilote : STEDMA, par exxos\nMesures sur STE : Reylan (NeoN)\n\n"
 "Correctifs cités dans cette aide :\nEmuTOS, par l'équipe EmuTOS\nHDACSIST, par Ninjabuffy et Orion_\nDMA Bliss, par mikro et Nerve\nICD Pro corrigé, par CyranoJ\nDMA Changer, par Robert (12MHz)" } };

/* ---- état ---------------------------------------------------------------- */
enum { V_MENU, V_DETAILS, V_AIDE, V_VEILLE };
enum { P_RIEN, P_BON, P_DEFAUT, P_NUL };        /* la puce */
enum { D_RIEN, D_SUR, D_RISQUE, D_HORS };       /* le pilote */
static W vue, page, puce, pil, fin_veille, deja; /* deja : défaut vu depuis le lancement, même si la puce a refroidi */
static UL veille_s, premier;                    /* durée de la surveillance, moment du premier défaut (secondes) */
static UL mauvais, essais;                      /* cumul de la surveillance */
static struct { W a, b, etat; UL dl, dw; char nom[14]; } grp[14]; static W ngrp;
static W prg, ap_id, win = -1, cw, ch, ncol, haut, W0, H0, LH;
static W dx, dy, dw_, dh;                       /* bureau */
static W wx, wy;                                /* zone de travail */
static W C_BON, C_MAL, C_GARE, C_GARE_T;        /* couleurs */
static char tampon[33000];

/* ---- mesures ------------------------------------------------------------- */
static UL pire(void) { UL s = vars.r[0] + vars.r[1] + vars.h[0] + vars.h[1]; return s; }
static void teste_puce(void) {
  vars.nser = 10000 / NACC; t_puce();
  if (vars.ctl != 32 || vars.buf || vars.r[2] || vars.r[3] || vars.h[2] || vars.h[3]) puce = P_NUL;
  else { if (pire()) deja = 1; puce = deja ? P_DEFAUT : P_BON; }
}
static void teste_pilotes(void) {
  W d, e; UL bits; static const char hors[1] = "";
  vars.mem = tampon; ngrp = 0; pil = D_HORS;
  adin[0] = 0; bits = vars.cum;                 /* lecteurs présents (lus par t_temps) */
  for (d = 2; d < 16; d++) if (bits >> d & 1) {
    char nom[14]; UL id;
    vars.drv = d; t_pilote();
    id = vars.nea[0] ? vars.nea[0] : 0;
    e = vars.dl ? D_RISQUE : vars.dw ? D_SUR : D_HORS;
    if (e == D_HORS) mets(nom, hors);
    else if (id == 0x50504844) mets(nom, "P. Putnik");
    else if (id == 0x55534844) mets(nom, "HDDriver");
    else if (id == 0x44464958) mets(nom, "DMAFIX");
    else if (id) { nom[0] = id >> 24; nom[1] = id >> 16; nom[2] = id >> 8; nom[3] = id; nom[4] = 0; }
    else mets(nom, "?");
    if (e == D_RISQUE) pil = D_RISQUE; else if (e == D_SUR && pil == D_HORS) pil = D_SUR;
    if (ngrp && grp[ngrp - 1].etat == e && grp[ngrp - 1].b == d - 1 && grp[ngrp - 1].dl == vars.dl) {
      int i; for (i = 0; nom[i] && nom[i] == grp[ngrp - 1].nom[i]; i++) ;
      if (nom[i] == grp[ngrp - 1].nom[i]) { grp[ngrp - 1].b = d; continue; } }
    grp[ngrp].a = grp[ngrp].b = d; grp[ngrp].etat = e; grp[ngrp].dl = vars.dl; grp[ngrp].dw = vars.dw;
    mets(grp[ngrp].nom, nom); ngrp++;
  }
}

/* ---- dessin ---------------------------------------------------------------- */
static void bloc(W x, W y, W w, W h, W c) {
  intin[0] = c; vdi(25, 0, 1, 0); intin[0] = 1; vdi(23, 0, 1, 0);
  ptsin[0] = x; ptsin[1] = y; ptsin[2] = x + w - 1; ptsin[3] = y + h - 1; vdi(114, 2, 0, 0); }
static void trame(W x, W y, W w, W h) {         /* gris, écran monochrome */
  intin[0] = 1; vdi(25, 0, 1, 0); intin[0] = 2; vdi(23, 0, 1, 0); intin[0] = 2; vdi(24, 0, 1, 0);
  ptsin[0] = x; ptsin[1] = y; ptsin[2] = x + w - 1; ptsin[3] = y + h - 1; vdi(114, 2, 0, 0); }
static void cadre(W x, W y, W w, W h, W ep) {
  bloc(x, y, w, ep, 1); bloc(x, y + h - ep, w, ep, 1); bloc(x, y, ep, h, 1); bloc(x + w - ep, y, ep, h, 1); }
static void ecrit(W x, W y, const char *s, int n, W c, W gras) {
  int i; intin[0] = c; vdi(22, 0, 1, 0); intin[0] = gras; vdi(106, 0, 1, 0);
  for (i = 0; i < n; i++) intin[i] = (unsigned char)s[i];
  ptsin[0] = x; ptsin[1] = y; vdi(8, 1, n, 0); }
static W demi;                                  /* 1 : positions en demi-lignes */
static W ligne(W l) { return wy + haut / 2 + (demi ? l * LH / 2 : l * LH); }
static void texte(W col, W l, const char *s, W c, W gras) { ecrit(wx + col * cw, ligne(l), s, len(s), c, gras); }
/* espace où l'on peut couper : ni après «, ni avant » : ? %, ni dans « page 4. » */
static W coupure(const char *s, int n) {
  return s[n] == ' ' && !(n && s[n - 1] == (char)0xae) && s[n + 1] != (char)0xaf && s[n + 1] != ':' && s[n + 1] != '?' && s[n + 1] != '%'
    && !(s[n + 1] >= '0' && s[n + 1] <= '9' && s[n + 2] == '.'); }
/* écrit en coupant entre les mots ; rend la ligne suivante */
static W para(W col, W l, W larg, W max, const char *s) {
  W pas = demi ? 2 : 1, fin = l + max * pas;
  while (*s && l < fin) { int n = 0, k = -1;
    while (s[n] && s[n] != '\n' && n < larg) { if (coupure(s, n)) k = n; n++; }
    if (s[n] && s[n] != '\n' && !coupure(s, n) && k > 0) n = k;
    if (n) ecrit(wx + col * cw, ligne(l), s, n, 1, 0);
    s += n; if (*s == ' ' || *s == '\n') s++; l += pas; }
  return l; }
/* pastille : verdict en gros, couleur franche, lisible aussi en noir et blanc */
static void pastille(W col, W l, const char *s, W genre) {   /* 0 neutre 1 bon 2 mal 3 gare */
  char b[40]; W x = wx + col * cw, y = ligne(l) - 2, w, h = ch + 3, c = 1; char *p = b;
  if (genre) { *p++ = genre == 1 ? 8 : '!'; *p++ = ' '; }   /* 8 = coche du jeu Atari */
  mets(p, s); s = b; w = (len(s) + 2) * cw;
  if (genre == 0) { bloc(x, y, w, h, 0); cadre(x, y, w, h, 1); }
  else if (genre == 1 && C_BON == 0) { bloc(x, y, w, h, 0); cadre(x, y, w, h, 2); }
  else if (genre == 3 && C_GARE == 0) {         /* pas de jaune : cadre rouge, ou gris en monochrome */
    if (C_MAL == 2) { bloc(x, y, w, h, 2); bloc(x + 3, y + 1, w - 6, h - 2, 0); c = 2; }
    else { trame(x, y, w, h); bloc(x + 5, y + 2, w - 10, h - 4, 0); cadre(x, y, w, h, 1); } }
  else { bloc(x, y, w, h, genre == 1 ? C_BON : genre == 2 ? C_MAL : C_GARE); cadre(x, y, w, h, 1);
         c = genre == 3 ? C_GARE_T : 0; }
  ecrit(x + cw, ligne(l), s, len(s), c, 1); }

/* ---- boutons ----------------------------------------------------------------- */
enum { B_TESTER = 1, B_VEILLE, B_DETAILS, B_AIDE, B_QUITTER, B_AVANT, B_APRES, B_RETOUR, B_LANGUE, B_STOP, B_CREDITS };
static struct { W id, x, w; } bou[7]; static W nbou;
static const char *nom_b(W id) { W bas = ncol < 50; switch (id) {
  case B_TESTER: return T("Tester", "Test"); case B_VEILLE: return T("Surveiller", "Watch");
  case B_DETAILS: return T("Détails", "Details"); case B_AIDE: return T("Aide", "Help");
  case B_QUITTER: return T("Quitter", "Quit"); case B_AVANT: return bas ? "<" : T("< Précédent", "< Previous");
  case B_APRES: return bas ? ">" : T("Suivant >", "Next >"); case B_RETOUR: return bas ? T("Fermer", "Close") : T("Fermer l'aide", "Close help");
  case B_CREDITS: return T("Crédits", "Credits");
  case B_LANGUE: return T("English", "Français"); default: return T("Arrêter", "Stop"); } }
static void pose_boutons(void) {
  static const W m[] = { B_TESTER, B_VEILLE, B_DETAILS, B_AIDE, B_CREDITS, B_QUITTER, 0 }, m2[] = { B_TESTER, B_VEILLE, B_DETAILS, B_AIDE, 0 },
    d[] = { B_RETOUR, B_AIDE, 0 }, a[] = { B_AVANT, B_APRES, B_LANGUE, B_RETOUR, 0 }, a2[] = { B_AVANT, B_APRES, B_LANGUE, B_CREDITS, B_RETOUR, 0 }, v[] = { B_STOP, 0 };
  const W *l = vue == V_DETAILS ? d : vue == V_AIDE ? (ncol < 50 ? a2 : a) : vue == V_VEILLE ? v : ncol < 50 ? m2 : m;
  W tot = 0, i, x, esp;
  for (nbou = 0; l[nbou]; nbou++) { bou[nbou].id = l[nbou];
    bou[nbou].w = ((l[nbou] == B_RETOUR && vue == V_DETAILS ? len(T("Fermer", "Close")) : len(nom_b(l[nbou]))) + 2) * cw - (ncol < 50 ? cw : 0); tot += bou[nbou].w; }
  esp = nbou > 1 ? (W0 - 2 * cw - tot) / (nbou - 1) : 0; if (esp > 2 * cw) esp = 2 * cw;
  x = (W0 - tot - esp * (nbou - 1)) / 2;
  for (i = 0; i < nbou; i++) { bou[i].x = x; x += bou[i].w + esp; } }
static W by(void) { return H0 - ch - 10; }
static void boutons(W enfonce) { W i;
  for (i = 0; i < nbou; i++) { W x = wx + bou[i].x, y = wy + by(), w = bou[i].w, h = ch + 6, dedans = bou[i].id == enfonce;
    const char *s = vue == V_DETAILS && bou[i].id == B_RETOUR ? T("Fermer", "Close") : nom_b(bou[i].id);
    bloc(x, y, w, h, dedans ? 1 : 0);
    cadre(x, y, w, h, i == 0 && vue != V_AIDE ? 2 : 1);
    ecrit(x + (w - len(s) * cw) / 2, y + 3, s, len(s), dedans ? 0 : 1, 0); } }

/* ---- les quatre vues ----------------------------------------------------------- */
static const char *machine(void) { return vars.mch > 1 ? T("Autre machine", "Other machine") : !vars.mch ? "ST" : vars.mste ? "Mega STE" : "STE"; }
static const char *en_clair(void) {             /* 100 lettres au plus : 3 lignes en basse résolution */
  if (vars.mch > 1) return T("BADDMA ne teste pas cette machine : ce défaut n'est prouvé que sur des STE.", "BADDMA does not test this machine: the fault is only proven on STEs.");
  if (puce == P_RIEN) return T("Clique sur Tester. Aucune donnée ne sera écrite sur tes disques.", "Click Test. No data will be written to your disks.");
  if (puce == P_NUL) return T("La puce ne répond pas comme prévu : ce test ne veut rien dire ici (émulateur ?).", "The chip does not answer as expected: this test means nothing here (emulator?).");
  if (puce == P_DEFAUT) return pil == D_RISQUE ?
      T("Danger : n'écris plus sur ce disque. Change d'abord de pilote : aide, page 4.", "Danger: stop writing to this disk. Change the driver first: Help, page 4.") :
    pil == D_SUR ? T("Ta puce a le défaut, mais ton pilote l'évite. Autre cause possible (10 %) : aide, page 5.", "Your chip has the fault but your driver avoids it. Another cause is possible (10%): Help, page 5.") :
      T("Ta puce a le défaut. Choisis un pilote sûr : aide, page 4.", "Your chip has the fault. Choose a safe driver: Help, page 4.");
  if (!vars.mch) return T("Aucun défaut vu. Il n'a d'ailleurs jamais été démontré sur un ST, seulement sur des STE.", "No fault seen. It has never been shown on an ST anyway, only on STEs.");
  if (fin_veille) return pil == D_RISQUE ?
      T("Aucun défaut en 2 heures : risque faible. Un pilote sans risque reste plus sûr : aide, page 4.", "No fault in 2 hours: low risk. A safe driver is still the better choice: Help, page 4.") :
      T("Aucun défaut à chaud. Une autre cause reste possible (10 %) : aide, page 5.", "No fault when hot. Another cause is still possible (10%): Help, page 5.");
  if (pil == D_RISQUE) return T("Aucun défaut pour l'instant, mais il peut apparaître à chaud. Surveille la puce 2 heures.", "No fault for now, but it may show up when hot. Watch the chip for 2 hours.");
  if (pil == D_SUR) return T("Ton pilote évite ce défaut, même à chaud. Autre cause possible (10 %) : aide, page 5.", "Your driver avoids this fault, even when hot. Another cause is possible (10%): Help, page 5.");
  return T("Aucun défaut vu, et pas de disque dur ACSI. Surveille la puce 2 heures pour en être sûr.", "No fault seen, and no ACSI hard disk. Watch the chip for 2 hours to be sure."); }

static void groupe(W i, char *d) {
  *d++ = 'A' + grp[i].a; *d++ = ':';
  if (grp[i].b > grp[i].a) { d = mets(d, T(" à ", " to ")); *d++ = 'A' + grp[i].b; *d++ = ':'; }
  d = mets(d, "  ");
  if (grp[i].etat == D_HORS) { mets(d, T("pas concerné", "not concerned")); return; }
  d = mets(d, grp[i].nom[0] == '?' ? T("pilote sans nom", "unnamed driver") : grp[i].nom);
  mets(d, grp[i].etat == D_RISQUE ? T(", à risque", ", at risk") : T(", sans risque", ", safe")); }

static void vue_menu(void) {
  W i, l, n = ncol - 4; demi = 1;
  char *p;
  if (ncol < 50) { p = mets(tmp, machine()); mets(p, T(", aucune donnée écrite", ", no data written")); texte(2, 0, tmp, 1, 0); }
  else { const char *s = T("Aucune donnée n'est écrite", "No data is written");   /* toujours visible */
    p = mets(tmp, T("Machine : ", "Machine: ")); mets(p, machine()); texte(2, 0, tmp, 1, 0); texte(ncol - 2 - len(s), 0, s, 1, 0); }
  texte(2, 3, T("1. LA PUCE DMA", "1. THE DMA CHIP"), 1, 1);
  if (vars.mch > 1) pastille(2, 6, T("PAS CONCERNÉE", "NOT CONCERNED"), 0);
  else if (puce == P_RIEN) pastille(2, 6, T("PAS ENCORE TESTÉE", "NOT TESTED YET"), 0);
  else if (puce == P_BON) pastille(2, 6, T("AUCUN DÉFAUT VU", "NO FAULT SEEN"), 1);
  else if (puce == P_DEFAUT) pastille(2, 6, T("DÉFAUT PRÉSENT", "FAULT FOUND"), 2);
  else pastille(2, 6, T("TEST NON VALABLE", "TEST NOT VALID"), 3);
  if (puce == P_BON) { p = nombre(tmp, essais); 
    if (veille_s) { p = mets(p, T(" essais en ", " tries in ")); p = nombre(p, veille_s < 60 ? veille_s : veille_s / 60); mets(p, veille_s < 60 ? T(" s, 0 erreur", " s, 0 error") : T(" min, 0 erreur", " min, 0 error")); }
    else mets(p, T(" essais, aucune erreur.", " tries, no error.")); texte(2, 9, tmp, 1, 0); }
  if (puce == P_DEFAUT && !mauvais) texte(2, 9, T("Vu plus tôt, pas à cet essai.", "Seen earlier, not in this run."), 1, 0);
  else if (puce == P_DEFAUT) { p = nombre(tmp, mauvais); p = mets(p, mauvais > 1 ? T(" erreurs sur ", " errors out of ") : T(" erreur sur ", " error out of ")); p = nombre(p, essais); mets(p, T(" essais.", " tries.")); texte(2, 9, tmp, 1, 0); }
  texte(2, 12, T("2. LE PILOTE DU DISQUE DUR", "2. THE HARD DISK DRIVER"), 1, 1);
  if (vars.mch > 1) pastille(2, 15, T("PAS CONCERNÉ", "NOT CONCERNED"), 0);
  else if (pil == D_RIEN) pastille(2, 15, T("PAS ENCORE TESTÉ", "NOT TESTED YET"), 0);
  else if (pil == D_SUR) pastille(2, 15, T("SANS RISQUE", "SAFE"), 1);
  else if (pil == D_RISQUE) pastille(2, 15, T("À RISQUE", "AT RISK"), puce == P_DEFAUT ? 2 : 3);
  else pastille(2, 15, T("PAS DE DISQUE ACSI", "NO ACSI DISK"), 0);
  { static const W ordre[] = { D_RISQUE, D_SUR, D_HORS }; W o;   /* le plus important d'abord */
    for (o = 0, l = 18; o < 3; o++) for (i = 0; i < ngrp && l < 24; i++) if (grp[i].etat == ordre[o]) { groupe(i, tmp); texte(2, l, tmp, 1, 0); l += 2; } }
  bloc(wx + 2 * cw, ligne(24) + 1, n * cw, 1, 1);
  texte(2, 25, T("EN CLAIR", "IN SHORT"), 1, 1);
  para(2, 27, n, 3, en_clair()); demi = 0; }

static void paire(W l, const char *s, W k) { char *p = mets(tmp, s); p = nombre(p, vars.r[k]);
  if (vars.mste) { p = mets(p, " / "); nombre(p, vars.h[k]); } texte(2, l, tmp, 1, 0); }
#define L(long_, court) (ncol < 50 ? (court) : (long_))
static void vue_details(void) {
  W i, l; char *p;
  texte(2, 0, vars.mste ? T("LA PUCE : ERREURS À 8 / 16 MHZ", "CHIP: ERRORS AT 8 / 16 MHZ") : T("LA PUCE : ERREURS", "CHIP: ERRORS"), 1, 1);
  if (puce == P_RIEN) { para(2, 1, ncol - 4, 3, T("Pas encore testée.", "Not tested yet.")); }
  else { paire(1, T(L("Écriture 32 bits, interne : ", "Écriture 32 interne: "), L("Write 32 bit, internal: ", "Write 32 internal  : ")), 0);
    paire(2, T(L("Écriture 32 bits, disque  : ", "Écriture 32 disque : "), L("Write 32 bit, disk    : ", "Write 32 disk      : ")), 1);
    paire(3, T(L("Écriture 16 bits, disque  : ", "Écriture 16 disque : "), L("Write 16 bit, disk    : ", "Write 16 disk      : ")), 2);
    paire(4, T(L("Lecture 32 bits, disque   : ", "Lecture 32 disque  : "), L("Read 32 bit, disk     : ", "Read 32 disk       : ")), 3);
    p = mets(tmp, T(L("Contrôle, 32 attendu      : ", "Contrôle (32)      : "), L("Check, 32 expected    : ", "Check (32)         : "))); nombre(p, vars.ctl); texte(2, 5, tmp, 1, 0);
    p = nombre(tmp, (UL)vars.nser * NACC); mets(p, T(" essais par ligne. Le défaut ne touche que l'écriture 32 bits.", " tries per line. The fault only hits 32 bit writes.")); para(2, 6, ncol - 4, 2, tmp);
    if (premier) { p = mets(tmp, T("Premier défaut : ", "First fault: ")); duree(p, premier); texte(2, 8, tmp, 1, 0); } }
  texte(2, 9, T("LE PILOTE, PENDANT UNE LECTURE", "THE DRIVER, DURING ONE READ") , 1, 1);
  if (pil == D_RIEN) texte(2, 10, T("Pas encore testé.", "Not tested yet."), 1, 0);
  for (i = 0, l = 10; i < ngrp && l < 16; i++) { p = tmp; *p++ = 'A' + grp[i].a; *p++ = ':';
    if (grp[i].b > grp[i].a) { *p++ = '-'; *p++ = 'A' + grp[i].b; *p++ = ':'; } else p = mets(p, "   ");
    if (grp[i].etat == D_HORS) mets(p, T("  aucun accès ACSI", "  no ACSI access"));
    else { p = mets(p, "  "); p = nombre(p, grp[i].dl); p = mets(p, T(" en 32 bits, ", " in 32 bit, ")); p = nombre(p, grp[i].dw); mets(p, T(" en 16 bits", " in 16 bit")); }
    texte(2, l++, tmp, 1, 0); } }
static void vue_aide(void) {
  char *p = mets(tmp, aide_t[fr][page]); 
  texte(2, 0, tmp, 1, 1); p = tmp; *p++ = '1' + page; *p++ = '/'; *p++ = '0' + NPAGE; *p = 0; texte(ncol - 5, 0, tmp, 1, 0);
  bloc(wx + 2 * cw, ligne(1) + 1, (ncol - 4) * cw, 2, C_MAL ? 4 : 1);
  para(2, 2, ncol - 4, 15, aide[fr][page]); }
static UL vu_mauvais;                          /* déjà à l'écran */
static void veille_bloc(W tout_) {              /* chaque seconde : ne redessine que ce qui change, sans clignoter */
  W x = wx + 2 * cw, y = ligne(7), w = (ncol - 4) * cw, h = LH + 4, k = veille_s < CONSEIL ? (W)((UL)(w - 4) * veille_s / CONSEIL) : w - 4; char *p;
  p = duree(tmp, veille_s); mets(p, T(" (conseil : 2 h)", " (advised: 2 h)"));
  intin[0] = 1; vdi(32, 0, 1, 0); texte(2, 5, tmp, 1, 0); intin[0] = 2; vdi(32, 0, 1, 0);   /* remplace, puis transparent */
  if (tout_) cadre(x, y, w, h, 1);
  if (k > 0) bloc(x + 2, y + 2, k, h - 4, C_BON ? C_BON : 1);
  if (!tout_ && mauvais == vu_mauvais) return;
  if (!tout_ && !vu_mauvais) bloc(x, ligne(9) - 2, w, ch + 3, 0);   /* efface le verdict précédent */
  if (mauvais) { p = mets(tmp, T("DÉFAUT PRÉSENT : ", "FAULT FOUND: ")); nombre(p, mauvais); pastille(2, 9, tmp, 2);
    p = mets(tmp, T("Premier défaut : ", "First fault: ")); duree(p, premier); texte(2, 11, tmp, 1, 0); }
  else if (deja) pastille(2, 9, T("DÉFAUT DÉJÀ VU AVANT", "FAULT SEEN EARLIER"), 3);
  else pastille(2, 9, T("AUCUN DÉFAUT VU", "NO FAULT SEEN"), 1); }
static void vue_veille(void) {
  texte(2, 0, T("SURVEILLANCE DE LA PUCE", "WATCHING THE CHIP"), 1, 1);
  para(2, 2, ncol - 4, 3, prg ? T("Laisse la machine allumée et cette fenêtre ouverte.", "Leave the machine on and this window open.")
    : T("Laisse la machine allumée. Tu peux continuer à te servir du bureau.", "Leave the machine on. You can keep using the desktop."));
  veille_bloc(1);
  para(2, 13, ncol - 4, 2, T("Il attend parfois plus de 30 min.\nArrête quand tu veux.", "The fault may take over 30 min.\nStop whenever you like."));
  texte(2, 16, T("Aucune donnée n'est écrite.", "No data is written."), 1, 0); }

static void dessine(void) {
  bloc(wx, wy, W0, H0, 0);
  if (vue == V_MENU) vue_menu(); else if (vue == V_DETAILS) vue_details(); else if (vue == V_AIDE) vue_aide(); else vue_veille();
  boutons(0); }
/* redessine la zone demandée, morceau visible par morceau visible */
static void rafraichit(W x, W y, W w, W h, W partiel) {
  W r[4]; if (win < 0) return;
  maj(1); souris(256);
  wind_get(win, 11, r);
  while (r[2] && r[3]) {
    W x1 = r[0] > x ? r[0] : x, y1 = r[1] > y ? r[1] : y, x2 = r[0] + r[2] < x + w ? r[0] + r[2] : x + w, y2 = r[1] + r[3] < y + h ? r[1] + r[3] : y + h;
    if (x1 < dx) x1 = dx; if (y1 < dy) y1 = dy; if (x2 > dx + dw_) x2 = dx + dw_; if (y2 > dy + dh) y2 = dy + dh;
    if (x2 > x1 && y2 > y1) { intin[0] = 1; ptsin[0] = x1; ptsin[1] = y1; ptsin[2] = x2 - 1; ptsin[3] = y2 - 1; vdi(129, 2, 1, 0);
      if (partiel == 1) veille_bloc(0); else if (partiel) boutons(partiel - 100); else dessine(); }
    wind_get(win, 12, r); }
  intin[0] = 0; vdi(129, 2, 1, 0);
  souris(257); maj(0); }
static void tout(void) { pose_boutons(); rafraichit(wx, wy, W0, H0, 0); }

/* ---- fenêtre --------------------------------------------------------------------- */
#define GENRE 0x0b                              /* titre, fermeture, déplacement */
static void ouvre(void) {
  W a[4], b[4]; static const char titre[] = " BADDMA " VERSION " - Atarinside ";
  if (win >= 0) { wind_set(win, 10, 0, 0, 0, 0); return; }
  a[0] = 100; a[1] = 100; a[2] = W0; a[3] = H0; wind_calc(0, GENRE, a, b);
  b[0] = dx + (dw_ - b[2]) / 2; b[1] = dy + (dh - b[3]) / 2; if (b[1] < dy) b[1] = dy; if (b[0] < dx) b[0] = dx;
  if (b[3] > dh) b[3] = dh; if (b[2] > dw_) b[2] = dw_;
  ain[0] = GENRE; ain[1] = b[0]; ain[2] = b[1]; ain[3] = b[2]; ain[4] = b[3]; win = aes(100, 5, 1, 0);
  if (win < 0) return;
  wind_set(win, 2, (W)((UL)titre >> 16), (W)(UL)titre, 0, 0);
  ain[0] = win; ain[1] = b[0]; ain[2] = b[1]; ain[3] = b[2]; ain[4] = b[3]; aes(101, 5, 1, 0);
  wind_get(win, 4, a); wx = a[0]; wy = a[1]; W0 = a[2]; H0 = a[3]; pose_boutons(); }
static void ferme(void) { if (win < 0) return; ain[0] = win; aes(102, 1, 1, 0); ain[0] = win; aes(103, 1, 1, 0); win = -1;
  if (vue == V_VEILLE) vue = V_MENU; }

static UL t_debut;
static void action(W id) {
  if (!id) return;
  rafraichit(wx, wy + by() - 1, W0, ch + 8, 100 + id);
  switch (id) {
    case B_TESTER: if (vars.mch > 1) break; souris(2); veille_s = premier = fin_veille = 0; teste_puce(); teste_pilotes();
      mauvais = pire(); essais = vars.mste ? 40000 : 20000; souris(0); vue = V_MENU; break;
    case B_VEILLE: if (vars.mch > 1) break; if (pil == D_RIEN) { souris(2); teste_pilotes(); souris(0); }
      t_temps(); t_debut = vars.now; veille_s = premier = fin_veille = 0; mauvais = essais = vu_mauvais = 0; vue = V_VEILLE; break;
    case B_STOP: vue = V_MENU; break;
    case B_DETAILS: vue = V_DETAILS; break; case B_AIDE: vue = V_AIDE; page = 0; break;
    case B_CREDITS: vue = V_AIDE; page = NPAGE - 1; break;
    case B_RETOUR: vue = V_MENU; break; case B_LANGUE: fr ^= 1; break;
    case B_AVANT: page = page ? page - 1 : NPAGE - 1; break; case B_APRES: page = page + 1 < NPAGE ? page + 1 : 0; break; }
  tout(); }
static void un_tour(void) {                     /* surveillance : une mesure courte par seconde */
  vars.nser = 1000 / NACC; t_puce(); if (vars.ctl != 32 || vars.buf || vars.r[2] || vars.r[3] || vars.h[2] || vars.h[3]) { puce = P_NUL; vue = V_MENU; tout(); return; }
  t_temps(); veille_s = (vars.now - t_debut) / 200;
  if (pire() && !mauvais) premier = veille_s ? veille_s : 1;
  mauvais += pire(); essais += vars.mste ? 4000 : 2000; if (mauvais) deja = 1; puce = deja ? P_DEFAUT : P_BON;
  fin_veille = !mauvais && veille_s >= CONSEIL;  /* continue jusqu'à ce qu'on l'arrête */
  rafraichit(wx, ligne(5) - 1, W0, 8 * LH, 1); vu_mauvais = mauvais; }

void principal(int est_prg) {
  W msg[8], i, ev, mx, my, touche, fini = 0, id = 0; static const char entree[] = "  BADDMA";
  prg = est_prg; ap_id = aes(10, 0, 1, 0);
  vh = aes(77, 0, 5, 0); cw = aout[1]; ch = aout[2];
  for (i = 0; i < 10; i++) intin[i] = 1; intin[10] = 2; vdi(100, 0, 11, 0); vh = contrl[6];
  { W coul = intout[13]; C_BON = coul >= 16 ? 4 : coul >= 4 ? 3 : 0; C_MAL = coul >= 4 ? 2 : 1; C_GARE = coul >= 16 ? 6 : 0; C_GARE_T = 1; }
  intin[0] = 0; intin[1] = 5; vdi(39, 0, 2, 0);  /* texte posé par le haut */
  intin[0] = 2; vdi(32, 0, 1, 0);                /* écriture transparente */
  { W r[4]; wind_get(0, 4, r); dx = r[0]; dy = r[1]; dw_ = r[2]; dh = r[3]; }
  ncol = dw_ / cw - 3; if (ncol > 60) ncol = 60; if (dw_ / cw < 50) ncol = 38;
  LH = ch + 1; haut = ch > 8 ? 12 : 4; W0 = ncol * cw; H0 = 17 * LH + haut + ch + 12; if (H0 > dh - ch - 4) H0 = dh - ch - 4;
  t_info(); fr = vars.fr ? 1 : 0; t_temps();
  if (prg) { souris(0); ouvre(); if (win < 0) goto sortie; }
  else { ain[0] = ap_id; adin[0] = (void *)entree; aes(35, 1, 1, 1); }
  while (!fini) {
    for (i = 0; i < 16; i++) ain[i] = 0;
    ain[0] = 0x13 | (vue == V_VEILLE && win >= 0 ? 0x20 : 0); ain[1] = 1; ain[2] = 1; ain[3] = 1; ain[14] = 1000; ain[15] = 0;
    adin[0] = msg; ev = aes(25, 16, 7, 1); mx = aout[1]; my = aout[2]; touche = aout[5]; id = 0;
    if (ev & 0x10) switch (msg[0]) {
      case 20: if (msg[3] == win) rafraichit(msg[4], msg[5], msg[6], msg[7], 0); break;
      case 21: if (msg[3] == win) wind_set(win, 10, 0, 0, 0, 0); break;
      case 22: if (msg[3] == win) { ferme(); if (prg) fini = 1; } break;
      case 28: if (msg[3] == win) { W a[4]; wind_set(win, 5, msg[4], msg[5], msg[6], msg[7]); wind_get(win, 4, a); wx = a[0]; wy = a[1]; } break;
      case 40: if (!prg) ouvre(); break;
      case 41: if (!prg) { win = -1; if (vue == V_VEILLE) vue = V_MENU; } break; }
    if (win < 0) continue;
    if (ev & 1) { W k = touche & 0xff; if (k >= 'a' && k <= 'z') k -= 32;
      if (vue == V_VEILLE) { if (k == 27 || k == 13 || k == 'A' || k == 'S') id = B_STOP; }
      else if (vue == V_AIDE) { if (k == 27 || k == 13 || k == 'F' || k == 'C') id = B_RETOUR; else if (touche == 0x4b00) id = B_AVANT; else if (touche == 0x4d00 || k == ' ') id = B_APRES; else if (k == 'E') id = B_LANGUE; }
      else if (vue == V_DETAILS) { if (k == 27 || k == 13 || k == 'F' || k == 'C') id = B_RETOUR; else if (k == 'A' || k == 'H') id = B_AIDE; }
      else { if (k == 13 || k == 'T') id = B_TESTER; else if (k == 'S' || k == 'W') id = B_VEILLE; else if (k == 'D') id = B_DETAILS;
             else if (k == 'A' || k == 'H' || (touche & 0xff00) == 0x6200) id = B_AIDE; else if (k == 'C') id = B_CREDITS; else if (k == 'Q' || k == 27) id = B_QUITTER; } }
    if (ev & 2) { W r[4]; ain[0] = mx; ain[1] = my;
      if (aes(106, 2, 1, 0) == win) { wind_get(0, 10, r);
        if (my >= wy + by() && my < wy + by() + ch + 6) for (i = 0; i < nbou; i++) if (mx >= wx + bou[i].x && mx < wx + bou[i].x + bou[i].w) id = bou[i].id;
        ain[0] = 1; ain[1] = 1; ain[2] = 0; aes(21, 3, 5, 0); } }   /* attend le relâchement */
    if (id == B_QUITTER) { ferme(); if (prg) fini = 1; continue; }
    if (id) { action(id); continue; }
    if (ev & 0x20 && vue == V_VEILLE) un_tour(); }
sortie:
  vdi(101, 0, 0, 0); aes(19, 0, 1, 0);
}
