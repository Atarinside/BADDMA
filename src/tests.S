| Copyright (c) 2026 Atarinside.com - GPL v2 ou ultérieure / GPL v2 or later (voir/see LICENSE)
| ======================================================================
|  BADDMA - moteur de test / test engine
|
|  Test de la puce : le defaut fait avancer le compteur d'adresse DMA du
|  GSTMCU ($FF8609/0B/0D) sans aucun transfert. On le met a une valeur
|  connue, on fait 10000 acces aux registres DMA, on relit. Aucune
|  commande disque n'est envoyee.
|  Test du pilote : on lui fait LIRE un secteur en mode trace et on compte
|  ses acces 32 et 16 bits a $FF8604. Rien n'est jamais ecrit.
|
|  Cause du defaut : Christian Zietz, www.chzsoft.de (2023).
| ======================================================================
	.text
	.equ	DMADATA,0xffff8604	| donnee / compteur de secteurs
	.equ	DMAHI,0xffff8609	| compteur d'adresse DMA
	.equ	DMAMID,0xffff860b
	.equ	DMALOW,0xffff860d
	.equ	MSTECPU,0xffff8e21	| Mega STE : vitesse et cache
	.equ	FLOCK,0x43e		| verrou disquette du TOS
	.equ	HZ200,0x4ba
	.equ	NACC,40			| acces par serie : interruptions coupees 0,7 ms.
					| Au-dela de 1,28 ms, des octets du clavier et de
					| la souris se perdent (BADDMA 2.6 : 1,7 ms).
	.equ	BUFSZ,4096

	.globl	t_info, t_puce, t_pilote, t_temps, vars
t_info:	lea	getinfo(%pc),%a0
	bra.s	super
t_puce:	lea	measure(%pc),%a0
	bra.s	super
t_pilote: lea	drvtest(%pc),%a0
	bra.s	super
t_temps: lea	gethz(%pc),%a0
super:	movem.l	%d2-%d7/%a2-%a6,-(%sp)
	lea	vars(%pc),%a6
	move.l	%a0,-(%sp)
	move.w	#38,-(%sp)		| Supexec
	trap	#14
	addq.l	#6,%sp
	movem.l	(%sp)+,%d2-%d7/%a2-%a6
	rts

getinfo:
	movem.l	%d2-%d7/%a2-%a5,-(%sp)
	clr.w	v_mch(%a6)
	clr.w	v_mste(%a6)
	clr.w	v_fr(%a6)
	move.l	0x4f2.w,%a0		| _sysbase
	move.l	8(%a0),%a0		| en-tete en ROM
	move.w	28(%a0),%d3		| os_conf : pays de la ROM
	lsr.w	#1,%d3
	and.w	#0x7f,%d3		| 127 = TOS multilingue, voir _AKP
	cmp.w	#2,%d3			| France
	beq.s	1f
	cmp.w	#7,%d3			| Suisse romande
	bne.s	2f
1:	move.w	#1,v_fr(%a6)
2:	move.l	0x5a0.w,%d0		| boite a cookies
	beq.s	9f
	move.l	%d0,%a0
3:	move.l	(%a0)+,%d0
	beq.s	9f
	move.l	(%a0)+,%d1
	cmp.l	#0x5f4d4348,%d0		| _MCH
	bne.s	4f
	swap	%d1
	move.w	%d1,v_mch(%a6)
	swap	%d1
	and.w	#0x10,%d1
	move.w	%d1,v_mste(%a6)
	bra.s	3b
4:	cmp.l	#0x5f414b50,%d0		| _AKP (langue), seulement si la ROM
	bne.s	3b			| ne dit pas elle-meme son pays
	cmp.w	#127,%d3
	bne.s	3b
	lsr.w	#8,%d1
	clr.w	v_fr(%a6)
	cmp.b	#2,%d1
	beq.s	5f
	cmp.b	#7,%d1
	bne.s	3b
5:	move.w	#1,v_fr(%a6)
	bra.s	3b
9:	movem.l	(%sp)+,%d2-%d7/%a2-%a5
	rts

gethz:	move.l	HZ200.w,v_now(%a6)
	move.l	0x4c2.w,v_cum(%a6)	| lecteurs presents
	rts

| ----------------------------------------------------------------------
|  Superviseur : les quatre mesures
|  r1 ecriture, acces 32 bits, registre interne (compteur de secteurs)
|  r2 ecriture, acces 32 bits, cote port disque dur
|  r3 ecriture, acces 16 bits (correctif), cote port disque dur
|  r4 lecture,  acces 32 bits, cote port disque dur (temoin)
| ----------------------------------------------------------------------
measure:
	movem.l	%d2-%d7/%a2-%a5,-(%sp)
	move.l	HZ200.w,%d1		| attend que la disquette soit libre
	add.l	#1000,%d1		| (5 secondes au plus)
1:	move.w	%sr,%d0
	or.w	#0x700,%sr		| test et prise du verrou en une fois
	tst.w	FLOCK.w
	beq.s	6f
	move.w	%d0,%sr
	cmp.l	HZ200.w,%d1
	bhi.s	1b
	or.w	#0x700,%sr
6:	move.w	#-1,FLOCK.w
	move.w	%d0,%sr
	lea	buffer(%pc),%a3		| motif temoin
	move.w	#BUFSZ/2-1,%d0
2:	move.w	#0xa55a,(%a3)+
	dbra	%d0,2b
	lea	DMADATA.w,%a4
	lea	v_r1(%a6),%a2
	moveq	#7,%d0
7:	clr.l	(%a2)+
	dbra	%d0,7b
	lea	v_r1(%a6),%a2
	tst.w	v_mste(%a6)
	beq.s	8f
	move.b	MSTECPU.w,%d0		| Mega STE : 8 MHz sans cache...
	move.b	%d0,v_sav(%a6)
	and.b	#0xfc,%d0
	move.b	%d0,MSTECPU.w
	nop
	bsr.s	four
	move.b	v_sav(%a6),%d0		| ... puis 16 MHz avec cache
	or.b	#3,%d0
	move.b	%d0,MSTECPU.w
	nop
	lea	v_h1(%a6),%a2
	bsr.s	four
	move.b	v_sav(%a6),MSTECPU.w	| vitesse d'origine
	nop
	bra.s	9f
8:	bsr.s	four
9:	bsr	control
	clr.w	v_buf(%a6)		| la memoire est-elle intacte ?
	lea	buffer(%pc),%a3
	move.w	#BUFSZ/2-1,%d0
4:	cmp.w	#0xa55a,(%a3)+
	beq.s	5f
	addq.w	#1,v_buf(%a6)
5:	dbra	%d0,4b
	move.w	#0x190,2(%a4)		| purge et etat de repos
	move.w	#0x090,2(%a4)
	nop
	move.w	#0,(%a4)		| 0 secteur
	nop
	move.w	#0x080,2(%a4)
	tst.w	2(%a4)
	clr.w	FLOCK.w
	movem.l	(%sp)+,%d2-%d7/%a2-%a5
	rts

four:	move.w	v_nser(%a6),%d5		| nombre de series
	subq.w	#1,%d5		| les 4 mesures, resultats en (a2)
3:	move.w	#0x190,%d2		| ecriture, registre interne
	moveq	#0,%d3
	bsr	series
	add.l	%d0,(%a2)
	move.w	#0x18a,%d2		| ecriture, port disque dur
	moveq	#0,%d3
	bsr	series
	add.l	%d0,4(%a2)
	moveq	#1,%d3			| idem, deux acces 16 bits
	bsr	series
	add.l	%d0,8(%a2)
	move.w	#0x08a,%d2		| lecture, port disque dur
	moveq	#0,%d3
	bsr	series
	add.l	%d0,12(%a2)
	dbra	%d5,3b
	rts

| d2 = mode, d3 = 0 acces 32 bits / 1 acces 16 bits
| retour d0.l = nombre de faux transferts (avance du compteur / 2)
series:	move.w	%sr,-(%sp)
	or.w	#0x700,%sr		| aucune interruption pendant la serie
	move.w	%d2,%d0			| bascule du sens : purge la FIFO
	and.w	#0x100,%d0
	or.w	#0x090,%d0
	move.w	%d0,%d1
	eor.w	#0x100,%d1
	move.w	%d1,2(%a4)
	nop
	move.w	%d0,2(%a4)
	nop
	move.w	#0,(%a4)		| 0 secteur : aucun transfert possible
	nop
	lea	buffer+BUFSZ/2(%pc),%a3
	move.l	%a3,%d0
	move.b	%d0,DMALOW.w		| ordre impose sur ST : bas, moyen, haut
	lsr.l	#8,%d0
	move.b	%d0,DMAMID.w
	lsr.l	#8,%d0
	move.b	%d0,DMAHI.w
	move.w	%d2,2(%a4)
	move.w	#60,%d6			| laisse finir un eventuel remplissage
12:	dbra	%d6,12b			| de la FIFO, puis lit le point de depart
	bsr	rdcnt
	move.l	%d0,%d1
	moveq	#0,%d4			| mot haut = donnee 0, mot bas = mode
	move.w	%d2,%d4
	moveq	#0,%d0
	move.w	#NACC-1,%d7
	tst.w	%d3
	bne.s	2f
1:	move.l	%d4,(%a4)		| <<< l'acces qui declenche le defaut
	moveq	#8,%d6
11:	dbra	%d6,11b
	dbra	%d7,1b
	bra.s	3f
2:	move.w	%d0,(%a4)		| <<< le correctif
	nop
	move.w	%d2,2(%a4)
	moveq	#8,%d6
21:	dbra	%d6,21b
	dbra	%d7,2b
3:	bsr	rdcnt			| le compteur a-t-il bouge ?
	sub.l	%d1,%d0
	lsr.l	#1,%d0
	move.w	(%sp)+,%sr
	rts

| Controle : programmer 1 secteur en ecriture fait lire 32 octets de RAM a
| la puce (remplissage de sa FIFO). Le compteur doit donc avancer de 32.
| Aucune commande n'est envoyee : rien ne sort vers le disque.
control:
	move.w	%sr,-(%sp)
	or.w	#0x700,%sr
	move.w	#0x090,2(%a4)
	nop
	move.w	#0x190,2(%a4)
	nop
	lea	buffer+BUFSZ/2(%pc),%a3
	move.l	%a3,%d0
	move.b	%d0,DMALOW.w
	lsr.l	#8,%d0
	move.b	%d0,DMAMID.w
	lsr.l	#8,%d0
	move.b	%d0,DMAHI.w
	bsr	rdcnt
	move.l	%d0,%d1
	move.w	#1,(%a4)		| 1 secteur : la FIFO se remplit
	move.w	#200,%d6
1:	dbra	%d6,1b
	bsr	rdcnt
	sub.l	%d1,%d0
	move.l	%d0,v_ctl(%a6)
	move.w	#0x090,2(%a4)		| purge
	nop
	move.w	#0,(%a4)
	nop
	move.w	(%sp)+,%sr
	rts

| ----------------------------------------------------------------------
|  Superviseur : lecture d'un secteur par le pilote, sous surveillance
| ----------------------------------------------------------------------
	.equ	RWFLAG,2		| 2 = LECTURE, sans test de changement
drvtest:
	movem.l	%d2-%d7/%a2-%a6,-(%sp)
	clr.l	v_dl(%a6)
	clr.l	v_dw(%a6)
	clr.w	v_rec(%a6)
	clr.l	v_pca(%a6)
	clr.l	v_nea(%a6)
	lea	v_ids(%a6),%a3		| noms des pilotes accroches a hdv_rw
	move.l	0x476.w,%d1
	moveq	#4,%d2			| cinq au plus
10:	clr.l	(%a3)
	and.l	#0xffffff,%d1
	btst	#0,%d1
	bne.s	13f
	cmp.l	#0x800,%d1
	bcs.s	13f
	cmp.l	#0xf00000,%d1
	bcc.s	13f
	move.l	%d1,%a0
	cmp.l	#0x58425241,-12(%a0)	| "XBRA"
	bne.s	13f
	move.l	-8(%a0),(%a3)+
	move.l	-4(%a0),%d1
	dbra	%d2,10b
	clr.l	(%a3)
13:	move.w	v_drv(%a6),%d0
	move.l	0x4c2.w,%d1		| lecteurs presents
	btst	%d0,%d1
	beq	9f
	move.l	0x24.w,v_otr(%a6)	| vecteur trace du 68000
	lea	tracer(%pc),%a0
	move.l	%a0,0x24.w
1:	move.w	v_drv(%a6),-(%sp)	| lecteur
	move.w	v_rec(%a6),-(%sp)	| secteur logique
	move.w	#1,-(%sp)		| un seul
	move.l	v_mem(%a6),-(%sp)
	move.w	#RWFLAG,-(%sp)
	move.l	0x476.w,%a0		| hdv_rw : entree du pilote
	or.w	#0x8000,%sr		| trace en marche
	jsr	(%a0)
	and.w	#0x7fff,%sr		| trace arretee
	lea	12(%sp),%sp
	lea	vars(%pc),%a6
	move.l	v_dl(%a6),%d0		| rien vu ? secteur sans doute deja en
	or.l	v_dw(%a6),%d0		| memoire cache : essaie plus loin
	bne.s	2f
	add.w	#64,v_rec(%a6)
	cmp.w	#512,v_rec(%a6)
	bne.s	1b
2:	move.l	v_otr(%a6),0x24.w
	move.l	v_pca(%a6),%d1		| nom le plus proche du code qui touche
	beq.s	9f			| la puce DMA, a 8 Ko au plus
	and.l	#0xffffff,%d1
	cmp.l	0x42e.w,%d1		| en ROM : pas de recherche
	bcc.s	9f
	move.l	#8192,%d3		| meilleure distance
	move.l	%d1,%d0
	sub.l	%d3,%d0
	cmp.l	#0x800,%d0
	bge.s	20f
	move.l	#0x800,%d0
20:	move.l	%d0,%a0
	move.w	#8191,%d2
21:	cmp.l	#0x58425241,(%a0)
	bne.s	23f
	move.l	%a0,%d0
	sub.l	%d1,%d0
	bpl.s	22f
	neg.l	%d0
22:	cmp.l	%d3,%d0
	bcc.s	23f
	move.l	4(%a0),%d4		| quatre caracteres lisibles, sinon ce
	moveq	#3,%d5			| n'est pas un nom
24:	cmp.b	#0x20,%d4
	bls.s	23f
	cmp.b	#0x7e,%d4
	bhi.s	23f
	ror.l	#8,%d4
	dbra	%d5,24b
	move.l	%d0,%d3
	move.l	%d4,v_nea(%a6)
23:	addq.l	#2,%a0
	dbra	%d2,21b
9:	movem.l	(%sp)+,%d2-%d7/%a2-%a6
	rts

| Appele avant chaque instruction du pilote. Decode l'instruction qui va
| etre executee et compte celles qui ecrivent en $FF8604.
| Pile : d0-d7/a0-a6 (60 octets), SR, PC.
tracer:	movem.l	%d0-%d7/%a0-%a6,-(%sp)
	lea	vars(%pc),%a6
	move.l	62(%sp),%a1
tr0:	move.w	(%a1)+,%d0
	cmp.w	#0x46fc,%d0		| move #x,sr couperait la trace : on le
	bne.s	1f			| fait a sa place en gardant le bit T
	move.w	(%a1)+,%d1
	btst	#13,%d1
	beq	trend
	or.w	#0x8000,%d1
	move.w	%d1,60(%sp)
	move.l	%a1,62(%sp)
	bra.s	tr0
1:	moveq	#0,%d7			| d7 = 1 : acces 32 bits
	move.w	%d0,%d1
	and.w	#0xf000,%d1
	cmp.w	#0x3000,%d1		| move.w
	beq.s	3f
	moveq	#1,%d7
	cmp.w	#0x2000,%d1		| move.l
	beq.s	3f
	move.w	%d0,%d1
	and.w	#0xff80,%d1
	cmp.w	#0x4880,%d1		| movem vers la memoire : ecritures collees
	bne	trend
	addq.l	#2,%a1			| masque des registres
	move.w	%d0,%d2
	and.w	#7,%d2			| registre
	move.w	%d0,%d1
	lsr.w	#3,%d1
	and.w	#7,%d1			| mode
	cmp.w	#2,%d1
	bcs	trend			| ext.w / ext.l
	cmp.w	#4,%d1
	beq	trend
	bra.s	5f
3:	move.w	%d0,%d1			| saute les mots de la source
	and.w	#0x3f,%d1
	cmp.w	#0x28,%d1
	bcs.s	4f			| modes 0 a 4 : aucun
	addq.l	#2,%a1
	cmp.w	#0x39,%d1		| adresse longue
	beq.s	2f
	cmp.w	#0x3c,%d1		| constante
	bne.s	4f
	tst.w	%d7
	beq.s	4f
2:	addq.l	#2,%a1
4:	move.w	%d0,%d1
	lsr.w	#6,%d1
	and.w	#7,%d1			| mode de destination
	move.w	%d0,%d2
	lsr.w	#8,%d2
	lsr.w	#1,%d2
	and.w	#7,%d2			| registre de destination
5:	cmp.w	#7,%d1
	bne.s	6f
	move.w	(%a1)+,%a0		| adresse courte (signe etendu)
	tst.w	%d2
	beq.s	8f
	subq.w	#1,%d2
	bne	trend
	move.l	-2(%a1),%a0		| adresse longue
	bra.s	8f
6:	cmp.w	#2,%d1
	bcs	trend			| vers un registre
	lea	66(%sp),%a0		| a7 du pilote
	cmp.w	#7,%d2
	beq.s	7f
	lsl.w	#2,%d2
	move.l	32(%sp,%d2.w),%a0	| a0 a a6
7:	cmp.w	#4,%d1
	bcs.s	8f			| (an), (an)+
	bne.s	71f
	subq.l	#2,%a0			| -(an)
	tst.w	%d7
	beq.s	8f
	subq.l	#2,%a0
	bra.s	8f
71:	move.w	(%a1),%d3
	cmp.w	#5,%d1
	bne.s	72f
	add.w	%d3,%a0			| d16(an)
	bra.s	8f
72:	move.w	%d3,%d2			| d8(an,xn)
	ext.w	%d2
	add.w	%d2,%a0
	move.w	%d3,%d2
	lsr.w	#8,%d2
	lsr.w	#2,%d2
	and.w	#0x3c,%d2
	cmp.w	#60,%d2
	beq	trend			| indice a7 : jamais vu
	move.l	0(%sp,%d2.w),%d2
	btst	#11,%d3
	bne.s	73f
	ext.l	%d2
73:	add.l	%d2,%a0
8:	move.l	%a0,%d1
	and.l	#0xffffff,%d1
	cmp.l	#0xff8604,%d1
	bne	trend
	tst.l	v_pca(%a6)		| adresse du premier acces vu
	bne.s	81f
	move.l	62(%sp),v_pca(%a6)
81:	tst.w	%d7
	beq.s	9f
	addq.l	#1,v_dl(%a6)
	bra	trend
9:	addq.l	#1,v_dw(%a6)
trend:	movem.l	(%sp)+,%d0-%d7/%a0-%a6
	rte

rdcnt:	moveq	#0,%d0			| d0 = compteur d'adresse DMA
	move.b	DMAHI.w,%d0
	lsl.l	#8,%d0
	move.b	DMAMID.w,%d0
	lsl.l	#8,%d0
	move.b	DMALOW.w,%d0
	rts

	.equ	v_mch,0
	.equ	v_mste,2
	.equ	v_fr,4
	.equ	v_buf,6
	.equ	v_r1,8			| 8 MHz : r1 a r4
	.equ	v_r2,12
	.equ	v_r3,16
	.equ	v_r4,20
	.equ	v_h1,24			| 16 MHz (Mega STE) : r1 a r4
	.equ	v_h2,28
	.equ	v_h3,32
	.equ	v_h4,36
	.equ	v_cum,40
	.equ	v_t0,44
	.equ	v_now,48
	.equ	v_sav,52
	.equ	v_ctl,56		| controle : octets precharges (32 attendus)
	.equ	v_dl,60			| pilote : acces 32 bits vus
	.equ	v_dw,64			| pilote : acces 16 bits vus
	.equ	v_mem,68		| tampon de lecture
	.equ	v_otr,72		| ancien vecteur trace
	.equ	v_drv,76
	.equ	v_rec,78
	.equ	v_ids,80		| 5 noms de 4 lettres + zero final
	.equ	v_nea,104		| nom le plus proche + zero final
	.equ	v_pca,112		| adresse du premier acces DMA du pilote
	.equ	v_nser,116		| series par mesure
vars:	.space	118
buffer:	.space	BUFSZ

