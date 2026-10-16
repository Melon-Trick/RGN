# Ground : porte et flux opposés — 16 octobre 2026

Catmull–Rom centripète explicitement choisi : **36/36 scènes à huit sphères par
plateforme**, soit **288 arrivées certifiées Windows et 288 Linux**. Le balayage
à seize reste partiel : **12/36** ; les 24 échecs par plateforme sont conservés.
Il s'agit du contrôle réactif : réservations désactivées, aucun CBS exécuté.

| Plateforme | Topologie | Sphères | Succès |
| --- | --- | ---: | ---: |
| Windows | doorway64 | 8 | 18/18 |
| Windows | doorway64 | 16 | 3/18 |
| Windows | counterflow64 | 8 | 18/18 |
| Windows | counterflow64 | 16 | 9/18 |
| Linux | doorway64 | 8 | 18/18 |
| Linux | doorway64 | 16 | 3/18 |
| Linux | counterflow64 | 8 | 18/18 |
| Linux | counterflow64 | 16 | 9/18 |

Chaque cohorte comporte trois dynamiques (originale/lente/rapide), deux poses
(identité ou quart de tour translaté) et trois ordres (direct/inverse/mélange19).
Seul le lissage3 est sélectionné ; profils, régions finales, géométrie, quotas,
seuil de progression1,25s et limite1800pas restent ceux des fixtures existantes.
Les acteurs viennent du même échantillonnage géométrique du catalogue64.
Toutes les scènes contiennent des courbes retenues ; aucun nom de fixture ou
choix de mode n'a été ajouté dans le comportement natif.

![Durée et verdict conservé](comparison.png)

Les croix indiquent la durée jusqu'au refus, jamais une arrivée. Toutes les144
scènes passent l'oracle de corps balayés, vitesses/accélérations/jerks et contrôles
de support enregistrés ; cela ne valide pas la physique dynamique d'un hôte.
Écart balayé minimum : 9.26415295166e-06m.
Prévisions retenues : 110032octets au plus
sur2Mio, compteur distinct du RSS ; aucun épuisement de quota de prévision.
Les scènes réussies finissent toutes au repos dans leur région originale.

## Quatre catégories de validation

1. Matrice native :72 rapports Windows et72 Linux, dont36/36 succès à huit
   et12/36 à seize. 72/72 paires de faits
   (trajectoires, arrivées, erreurs, pas) identiques ; détail des écarts dans
   [cross-platform.json](cross-platform.json). Les durées CPU sont exclues.
2. Gardes permanentes via development.py :5/5 CTest, 36 scènes positives des deux
   nouvelles topologies, les12 scènes historiques et10 contrats de l'oracle.
   Le producteur conserve six échecs historiques et douze échecs de topologies
   lorsque le reporter manque ; famille non qualifiée refusée. Même garde CLI
   Linux. Six contrats de sélection development et py_compile passent.
3. Balayage exploratoire :18 scènes Windows, modes2/3/9, deux topologies,
   populations4/8/16 ;15/18 succès, trois refus conservés. Cela ne qualifie pas
   les familles2/9 sur toute la matrice. Les observations3600pas ci-dessous
   conservent le verdict et le préfixe natifs de leurs propres exécutions Linux.
4. Quatre profils CPU Linux :499Hz, DWARF65528, faits et compteurs identiques
   à leurs propres replays non instrumentés. Aucun gain CPU revendiqué entre
   scènes effectuant des travaux différents. Le noyau/binaire n'est pas modifié.

## Coût observé et limites de progression

| Cas | Pas | CPU échantillonné ms | Prévision d'arrêt incluse | Support Ground inclus |
| --- | ---: | ---: | ---: | ---: |
| counterflow64-16-mode-2 | 461 | 1486.97 | 56.60% | 7.01% |
| counterflow64-16-mode-3 | 787 | 3088.18 | 56.13% | 9.21% |
| doorway64-16-mode-2 | 807 | 3176.35 | 57.35% | 14.70% |
| counterflow64-16-mode-3-quarter-turn | 478 | 1889.78 | 58.22% | 7.95% |

Ces pourcentages inclusifs se recouvrent, ils ne s'additionnent pas.
Fréquence perdue/inconnue : voir les logs perf et profiles.json, sans masquer
les diagnostics. Les quatre profils retenus ont0% de symboles inconnus et
aucune perte signalée. Le premier enregistrement du flux mode2 a perdu un
bloc ; il est conservé sous Linux/profiles-rejected et exclu des mesures.
Son rejeu isolé utilise1024pages de tampon perf ; les
faits et compteurs restent identiques. Les fichiers perf.data restent sous build, avec SHA/taille
dans profile-recordings.json ; stacks complets et SVG sont retenus.

| Observation explicite sans modifier le seuil | Pas observés | Au repos dans leur région |
| --- | ---: | ---: |
| counterflow64-16-mode-2 | 823 | 16/16 |
| doorway64-16-mode-2 | 3600 | 15/16 |
| counterflow64-16-mode-3-quarter-turn | 813 | 16/16 |

La porte étudiée conserve un acteur à5,1385547m de son but pour un rayon
d'arrivée demandé de5m ; aucun déplacement sur les75derniers intervalles,
aucun refus de corps. Les15autres sont au repos dans leurs régions. Ce cas
conserve donc un obstacle concret à l'arrivée après60s, distinct des deux
flux observés qui terminent après leur première alerte. Le rayon demandé
n'est jamais élargi pour compter ce cas comme réussi.

![Profils des quatre situations](flames-overview.png)

Les refus tardifs et les flux face à face doivent être distingués : une
prévision de freinage sûre garantit la séparation, pas un ordre de passage
global ni une arrivée avant le seuil de progression. Les observations finies
ne prouvent aucune impossibilité universelle. Ne pas augmenter les défauts,
effacer les alertes ou généraliser les succès à seize selon la seule scène
d'origine. Prochaine action :traiter la coordination des flux face à face et
l'attente terminale, avec rotations/ordres et régions originales comme gardes.
Le retour discret Hermite1, les constantes de projection KIN-001, les grands
refus de réservation Ground et la parité C/Java des topologies à huit restent
ouverts. PLAN-001 et ARCH-001 ne sont pas clos.

## Reproduction et intégrité

```powershell
python tools/test/development.py --scope editor-crowd-topologies --build build/Windows/editor --configuration Release --jobs 2
```

La campagne diagnostique ajoute --agents 16 aux deux topologies, avec
crowd_arrival_region.py --smoothing-mode 3 et les trois dynamiques.
Les arguments réels sont conservés dans les reçus et recettes de l'archive.
[native-reports.zip](native-reports.zip) contient les JSON natifs complets,
entrées, régions originales, résumés, logs et profils textuels. ZIP/BZIP2 sans perte,
CRC et relecture de l'oracle pour144 rapports contrôlés. Aucun décimateur,
décodeur spécial ou réencodage de flottants nécessaire. Extraction standard :
python -m zipfile -e native-reports.zip output. Les scènes/paramètres
ont été comparés aux générateurs avant archivage ; les SHA de chaque membre
sont dans archive-manifest.json, binaires dans runners.json.

Source de production, ABI, schéma, défauts et baseline164 inchangés. Le build
incrémental est sans travail natif ; aucun nouveau passage Java, Recast,
21benchmarks ou qualification Studio globale n'est revendiqué pour ce lot de
tests. Leurs preuves précédentes restent datées dans les rapports propriétaires.

Revue d'architecture du lot : la variation appartient à la fixture Python,
l'exécution utilise le runner natif existant et l'oracle reste indépendant.
Le nouveau paramètre de topologie compose les générateurs partagés ; aucune
implémentation d'algorithme, copie Java ou branche par scène n'est ajoutée au
natif. Les anciens appels de fixture et noms des12cas restent compatibles.
Cette revue locale ne certifie pas la conformité de tout le projet.
