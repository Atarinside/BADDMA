# BADDMA 2.7

(c) 2026 - Atarinside.com. Sous licence GNU GPL v2 ou ultérieure.

*English version: [README.md](README.md)*

BADDMA cherche le défaut « bad DMA » des Atari STE, **sans écrire aucune donnée sur vos disques**.
Il répond à deux questions :

1. **Votre puce DMA a-t-elle le défaut ?**
2. **Votre pilote de disque dur peut-il le déclencher ?**

Il faut les deux pour perdre des données.

<p align="center">
<img src="screenshots/ok_fr.png" width="49%" alt="Fenêtre de BADDMA : aucun défaut vu, pilote à risque">
<img src="screenshots/fault_fr.png" width="49%" alt="Fenêtre de BADDMA : défaut présent, pilote à risque">
</p>
<p align="center"><i>À gauche : un vrai Mega STE, sans défaut vu. À droite : un STE à puce défectueuse
(émulateur Hatari modifié pour imiter le défaut).</i></p>

## Le défaut en bref

Sur certains STE, l'ancienne puce DMA (`C025913-38`) relâche un de ses signaux trop tard. Quand un pilote de
disque dur envoie ses commandes par accès 32 bits, le compteur d'adresse DMA avance tout seul : une **écriture** sur le
disque perd alors quelques octets. La lecture n'est pas touchée. Le défaut n'apparaît souvent qu'à chaud.

La cause a été trouvée et mesurée par Christian Zietz en 2023 :
[son enquête, en anglais](https://www.chzsoft.de/site/hardware/new-atari-ste-bad-dma-investigation/).
Le correctif logiciel consiste à utiliser des accès 16 bits.

[Reylan (Arnaud / NeoN) l'a vérifié](https://www.atari-forum.com/viewtopic.php?p=508624#p508624) en décembre 2026 sur un vrai 1040 STE qui a le défaut, en alternant les deux
méthodes pendant 110 minutes :

| Commandes envoyées par | Écritures | Abîmées |
|---|---|---|
| Accès 32 bits | 12 648 | 6 702 |
| Accès 16 bits, deux variantes | 12 648 chacune | 0 |

La première écriture abîmée est arrivée au bout de presque 32 minutes. À 64 minutes, une série entière de 100 écritures a
échoué pour la première fois. Chaque écriture abîmée a perdu 2 à 12 octets, de plus en plus à mesure que la machine chauffait.

### Quelles machines ?

| Machine | Ce qu'on sait | BADDMA |
|---|---|---|
| STE | Prouvé sur certaines machines | Teste |
| Mega STE | Aucun cas documenté. Possible en théorie avec l'ancienne puce : même contrôleur mémoire que le STE | Teste |
| ST, STF, Mega ST | Jamais prouvé. Des problèmes de DMA ont été signalés sur des STF, sans preuve que ce soit ce défaut | Teste |
| TT, Falcon | Aucun cas documenté | Ne teste pas |

## Utilisation

1. Téléchargez [`BADDMA.PRG`](https://github.com/Atarinside/BADDMA/raw/main/bin/BADDMA.PRG), ou l'image de disquette
   [`BADDMA.ST`](https://github.com/Atarinside/BADDMA/raw/main/bin/BADDMA.ST) (Gotek, vraie disquette). Les deux sont dans le dossier `bin`.
2. Lancez `BADDMA.PRG` et cliquez sur **Tester**. Cela prend quelques secondes.
3. Lisez **En clair**, en bas de la fenêtre : la phrase vous dit quoi faire.
4. Aucun défaut vu ? Cliquez sur **Surveiller** et laissez la machine allumée. La surveillance dure jusqu'à ce que vous
   l'arrêtiez. Le défaut peut attendre plus de 30 minutes : 2 heures sont conseillées.

**En accessoire de bureau** : c'est le même fichier. Copiez-le à la racine du disque de démarrage sous le nom `BADDMA.ACC`,
puis redémarrez. Il surveille alors la puce pendant que vous utilisez le bureau. Lancé en programme, il occupe la machine
pendant la surveillance.

L'interface est en français sur un TOS français, et en anglais sur tous les autres. Le bouton **English / Français** de
l'aide permet de changer à la main.

| Touche | Action |
|---|---|
| T | Tester |
| S | Surveiller, jusqu'à ce que vous l'arrêtiez |
| D | Détails : les chiffres |
| A | Aide |
| C | Crédits |
| Q ou Échap | Quitter |
| Flèches, espace | Changer de page dans l'aide |

## Ce que veut dire le résultat

| La puce | |
|---|---|
| **Défaut présent** | Ancienne puce DMA, trop lente sur cette machine |
| **Aucun défaut vu** | Puce récente, ou ancienne qui passe encore |
| **Test non valable** | La puce ne répond pas comme prévu (émulateur non modifié, par exemple) |

| Le pilote | |
|---|---|
| **À risque** | Il fait des accès 32 bits : sans effet avec une puce saine, dangereux avec une puce défectueuse |
| **Sans risque** | Il fait des accès 16 bits, même une puce défectueuse fonctionne |
| **Pas concerné** | Ce lecteur ne passe pas par le port ACSI |

### Si votre puce a le défaut

N'écrivez plus sur le disque tant que le pilote est « à risque ». Choisissez ensuite une de ces solutions, puis relancez
BADDMA :

- une version de développement récente d'[EmuTOS](https://emutos.sourceforge.io) (la version 1.4 n'a pas le correctif) ;
- [ICD Pro corrigé](https://forums.atariage.com/topic/384066-icd-tools-possible-patch-for-bad-dma/) ;
- HDDRIVER corrigé avec [DMA Bliss](https://github.com/mikrosk/hddriver-patch) ;
- [HDACSIST](https://flab.se/hdacsist/), un pilote gratuit, sans risque d'origine (il lui faut un disque avec des partitions de
  type PC) ;
- une puce DMA `C398739`, ou un [DMA Changer](https://forum.atari-home.de/index.php?topic=17461.20).

Réservez ces correctifs logiciels aux machines défectueuses : personne n'a vérifié que les accès 16 bits conviennent aux
toutes premières puces DMA (`C025913-20`, ST de 1985).

## Fonctionnement

**La puce.** BADDMA met le compteur d'adresse DMA à une valeur connue, fait 10 000 accès aux registres DMA, puis relit le
compteur. S'il a bougé, le défaut est là. Aucune commande n'est envoyée au disque. Sur Mega STE, le test se fait à 8 MHz,
puis à 16 MHz. Un contrôle vérifie que le compteur avance bien quand il le doit.

**Le pilote.** BADDMA demande au pilote de **lire** un secteur sur chaque lecteur, le suit pas à pas (mode trace du 68000)
et compte ses accès 32 bits et 16 bits à la puce DMA.

Pilotes essayés à ce jour, d'origine et avec un correctif quand il existe :

| Pilote | D'origine | Avec un correctif |
|---|---|---|
| HDDRIVER 11.02 et 11.03 | À risque | Pas essayé |
| HDDRIVER 13.02 (démo) | À risque | **Sans risque** une fois corrigé par DMA Bliss 0.2 |
| ICD Pro 6.5.5 | À risque | **Sans risque** une fois corrigé par CyranoJ |
| AHDI 6.061 | À risque | Pas de correctif connu |
| Pilote de P. Putnik (2013) | À risque | Pas essayé |
| EmuTOS 1.4 | À risque | **Sans risque** dans la version de développement du 24 décembre 2026 |
| HDACSIST 1.3.1 | **Sans risque** | Inutile |
| CosmosEx (`CE_DD`) | **Sans risque** | Inutile |

## Et si c'est autre chose ?

BADDMA ne cherche que ce défaut. Même sans défaut vu, ou avec un pilote sans risque, il reste **environ 10 % de risque**
d'erreurs DMA dues à un autre problème : alimentation fatiguée, câble ou mauvais contact, résistances de la carte mère, carte
ou disque en fin de vie.

**Ce chiffre est une estimation, pas une mesure** : aucun pourcentage mesuré n'a été trouvé. Il tient compte de ce que la
cause connue n'explique pas :

- exxos signale [d'autres facteurs](https://www.exxosforum.co.uk/forum/viewtopic.php?t=6277) (alimentation, bruit sur le bus,
  révision de carte mère), et quelques échecs même avec des accès 16 bits ;
- des [erreurs de lecture sur des STE chauds](https://www.atari-forum.com/viewtopic.php?t=16745) ont été signalées fin 2026,
  alors que ce défaut ne touche que l'écriture.

Gardez toujours une copie de vos données.

## Résultats sur de vraies machines

| Machine | Résultat |
|---|---|
| STE avec le défaut | Rien à froid. Après environ 15 minutes, **19 993 erreurs sur 20 000 essais** (30 décembre 2026, version 2.7) |
| STE à puce récente C398739 | Aucun défaut vu, comme prévu |
| Mega STE | Aucun défaut vu, 2 348 000 essais en 11 minutes |

BADDMA a aussi été essayé dans un émulateur modifié pour imiter le défaut. Les chiffres des écritures en 32 et 16 bits, plus
haut dans cette page, viennent d'un autre programme, écrit par Reylan.

## Limites

- **Un seul STE défectueux a été testé pour l'instant.** Votre résultat m'intéresse :
  [ouvrez un ticket](https://github.com/Atarinside/BADDMA/issues).
- Aucun programme ne peut lire la référence de la puce. « Aucun défaut vu » ne prouve pas que la puce est récente.
- Le pilote est observé pendant une lecture. BADDMA suppose qu'il envoie ses commandes d'écriture de la même façon, ce qui
  a été vérifié avec huit pilotes.
- L'accessoire de bureau n'a été essayé que dans un émulateur.

## Compilation

Python 3 et un GCC m68k. Sous Debian ou Ubuntu : `apt install gcc-m68k-linux-gnu`, puis `python3 build.py`.
Le résultat est `bin/BADDMA.PRG`.

## Crédits

- Cause du défaut : Christian Zietz ([czietz](https://www.atari-forum.com/memberlist.php?mode=viewprofile&u=24978),
  [chzsoft.de](https://www.chzsoft.de)).
- Mesures sur un vrai STE défectueux : [Reylan](https://www.atari-forum.com/memberlist.php?mode=viewprofile&u=29097) (Arnaud / NeoN). Ses chiffres ont montré que 30 minutes de
  surveillance ne suffisaient pas.
- Idée de tester aussi le pilote : le programme STEDMA d'[exxos](https://www.atari-forum.com/memberlist.php?mode=viewprofile&u=304)
  ([exxosforum.co.uk](https://www.exxosforum.co.uk)).
- DMA Bliss : Nerve / Ephidrena ([version 0.1](https://github.com/kareandersen/hddriver-patch)) et
  [mikro](https://www.atari-forum.com/memberlist.php?mode=viewprofile&u=2009) ([version 0.2](https://github.com/mikrosk/hddriver-patch)).
- HDACSIST : Ninjabuffy, d'après un pilote d'Orion_ ([dépôt de Fredrik Lindholm](https://github.com/flindholm-lab/HDACSIST)).
- Correctif ICD Pro : [CyranoJ](https://forums.atariage.com/profile/11520-cyranoj/).
- DMA Changer : Robert ([12MHz](https://www.atari-forum.com/memberlist.php?mode=viewprofile&u=33775),
  [R^2](https://forum.atari-home.de/index.php?action=profile;u=4180)).
- Les auteurs d'[EmuTOS](https://emutos.sourceforge.io) et de [Hatari](https://hatari.tuxfamily.org), utilisés pour les essais.
- Créé avec l'aide de [Claude](https://claude.com), d'Anthropic.

BADDMA est fourni sans aucune garantie : voir le fichier [LICENSE](LICENSE).
