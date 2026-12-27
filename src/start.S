| Copyright (c) 2026 Atarinside.com - GPL v2 ou ultérieure / GPL v2 or later (voir/see LICENSE)
| Demarrage (programme ou accessoire), appels AES/VDI, calculs 32 bits 68000
	.text
	.globl	_start, aes_call, vdi_call, gemdos_bcostat
	.extern	principal
_start:	move.l	%a0,%d0			| accessoire : a0 = page de base
	bne.s	1f
	move.l	4(%sp),%a5		| programme : rend la memoire inutile
	lea	pile,%sp
	move.l	12(%a5),%d0
	add.l	20(%a5),%d0
	add.l	28(%a5),%d0
	add.l	#0x100,%d0
	move.l	%d0,-(%sp)
	move.l	%a5,-(%sp)
	clr.w	-(%sp)
	move.w	#0x4a,-(%sp)
	trap	#1
	lea	12(%sp),%sp
	move.l	#1,-(%sp)
	bra.s	2f
1:	lea	pile,%sp
	clr.l	-(%sp)
2:	jsr	principal
	clr.w	-(%sp)
	trap	#1
aes_call:
	movem.l	%d2-%d7/%a2-%a6,-(%sp)
	move.l	#aespb,%d1
	move.w	#200,%d0
	trap	#2
	movem.l	(%sp)+,%d2-%d7/%a2-%a6
	rts
vdi_call:
	movem.l	%d2-%d7/%a2-%a6,-(%sp)
	move.l	#vdipb,%d1
	moveq	#115,%d0
	trap	#2
	movem.l	(%sp)+,%d2-%d7/%a2-%a6
	rts

	.globl	__mulsi3, __udivsi3, __umodsi3, __divsi3, __modsi3
__mulsi3:
	move.w	4(%sp),%d0
	mulu	10(%sp),%d0
	move.w	6(%sp),%d1
	mulu	8(%sp),%d1
	add.w	%d1,%d0
	swap	%d0
	clr.w	%d0
	move.w	6(%sp),%d1
	mulu	10(%sp),%d1
	add.l	%d1,%d0
	rts
udm:	movem.l	%d2-%d3,-(%sp)		| d0 / d1 -> d0 quotient, d1 reste
	moveq	#0,%d2
	moveq	#31,%d3
1:	add.l	%d0,%d0
	addx.l	%d2,%d2
	cmp.l	%d1,%d2
	bcs.s	2f
	sub.l	%d1,%d2
	addq.b	#1,%d0
2:	dbra	%d3,1b
	move.l	%d2,%d1
	movem.l	(%sp)+,%d2-%d3
	rts
__udivsi3:
__divsi3:				| jamais de nombre negatif ici
	move.l	4(%sp),%d0
	move.l	8(%sp),%d1
	bra.s	udm
__umodsi3:
__modsi3:
	move.l	4(%sp),%d0
	move.l	8(%sp),%d1
	bsr.s	udm
	move.l	%d1,%d0
	rts
	.bss
	.even
	.space	4096
pile:	.space	8
