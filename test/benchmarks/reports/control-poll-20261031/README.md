# Fitter : domaines actifs après échec local

Qualification ciblée du 31 octobre 2026, parent `25a59f3f3`, ARCH-001/KIN-001.
Le noyau commun retrouve des contrôles admissibles éloignés lorsque les axes
traités ensuite ont changé la réponse des axes précédents. Aucun réglage,
plafond, sweep utilisateur, API/ABI ou chemin par scène ajouté.

| Même matrice physique, 48 cas par OS | Parent | Windows | Linux |
| --- | ---: | ---: | ---: |
| Allers réellement terminés | 20 | 26 | 26 |
| Allers-retours réellement terminés | 16 | 19 | 18 |
| Anciens allers-retours exactement conservés, CSV et mesures | 16 | 16 | 16 |
| Refus d’actionnement avec témoin de grille soutenu | 12 Windows / 11 Linux | 1 | 1 |

Les nouvelles fins complètes communes sont `barrier-spline-5` (701 updates) et
`barrier-natural-11` (747). `barrier-natural-0` termine aussi sous Windows
(689), mais refuse le retour sous Linux (588). Cette différence reste visible.
Chaque nouvelle arrivée complète est observée avec vitesse réelle nulle aux
deux destinations, sous 2048 updates par jambe. Aucun plafond n’est augmenté.
Restent 24/25 refus natifs Windows/Linux, quatre de support et un certificat
terminal par OS ; aucun plafond de pas. Le seul refus natif avec témoin soutenu
est maintenant `barrier-natural-7`. Les 23/24 autres n’ont pas de témoin dans
la grille finie ; cela ne démontre aucune impossibilité physique.

## Cause et correction

L’observation temporaire conserve le meilleur contrôle natif et le premier
témoin indépendant soutenu depuis la même capture. Par exemple, sur le refus
initial de `barrier-natural-10`, la recherche retient throttle=0,0625 avec
steering=1/lift=−1, violation=0,134883 ; le témoin throttle=0,5, avec les mêmes
autres axes, a une violation nulle. Les trois autres premiers contre-exemples
montrent également un seul axe éloigné, activé après le passage de cet axe.
Ces valeurs sont des observations de fixture, jamais des règles de production.
Les deux headers Lab instrumentés sont restaurés octet pour octet avant les
qualifications finales ; leurs versions observées et preuves sont archivées.

La seule approximation quadratique sur toute la boîte réduit les violations
mais ne franchit aucun de ces quatre anciens refus. Le noyau final, après
échec de la recherche historique et de ses modèles locaux, propose les points
dyadiques signés du domaine normalisé entre la saturation et la sonde locale
existante, puis un modèle quadratique de domaine. Les bornes ±1 et le milieu
0 sont structurels ; les niveaux découlent de la sonde existante 1/16. Aucun
nouveau calibrage métier. L’index entier et `ldexp` reproduisent exactement
les niveaux 1, 1/2, 1/4 et 1/8 du premier essai, sans induction flottante.

Les diagonales, termes croisés et solveur du modèle local sont réutilisés.
Une proposition stationnaire ou sur un axe n’est jamais une certification :
le même évaluateur, ses contraintes natives/support et son évaluation immédiate
finale décident. Pas de relâchement, régularisation, retry hôte, remboursement
ou transfert d’autorité. La recherche sort dès qu’une nouvelle phase trouve
un contrôle admissible. Les anciens fits déjà réussis n’atteignent pas ces phases.

La documentation primaire [NLopt](https://nlopt.readthedocs.io/en/latest/NLopt_Algorithms/)
rappelle les limites des modèles quadratiques sur des réponses non lisses.
Cette consultation motive la vérification directe et les sondes hors du modèle ;
ce code ne réimplémente ni COBYLA ni BOBYQA et n’importe aucune bibliothèque.

## Contrat, architecture et coût

Propriétaire unique : `motion/models/motion_driver_search.h` (495 lignes).
`ControlSearch` compose statiquement `MotionControlEvaluator`, sans World,
source ou état retenu. `ControlQuadraticModel` reste un calcul local partagé.
Le driver garde validation, objectifs, rollout, crédits et dernière porte native.
Intent reste le target du driver ; Candidate est le contrôle proposé ;
`MotionControlScore` décrit seulement l’évaluation échantillonnée, sans certificat
de monde. Admission/revalidation et ExecutionAuthority restent chez leurs
propriétaires de mouvement et World. Aucun événement ou bus ajouté au calcul pur.
SRP/DIP/ISP conservés ; substituabilité inclut erreurs originales, finitude,
normalisation et crédits cumulés. Aucune dépendance hôte ou branche consommateur
spécifique à cet algorithme. Les limites héritées restent ARCH-001/KIN-001.

Pour D=7 axes, R=5 rayons existants, L=4 niveaux : phase extérieure ≤2DL=56
évaluations, O(LD²) copies/arithmétique, O(D) stack. Modèle de domaine
≤3D+D(D−1)/2+1=43 évaluations, O(D³) calcul et O(D²) stack. Aucune allocation
ou mémoire retenue propre ; intégration, callbacks, verrouillage et reclamation
du provider restent exclus. Avec S=1, tout le préfixe refusé reste borné par
205+180+56+43=484, sous la borne conservatrice contrainte existante 2233.
Les sweeps publics et les crédits cumulés effectifs restent inchangés.

Le correctif coûte du travail : deux refus historiques `reserved_work kind=0`
passent de 2425 à 2880 intégrations chacun, toujours actual=reported, état
conservé. Travail total des 48 parcours : 8 978 828→10 095 477 Windows et
8 986 943→10 092 800 Linux, avec plus de parcours réellement exécutés.
Maximum observé 913 614, sous le plafond original 81 920 000.
Le profil Callgrind ciblé `driven-motion --legacy-contracts-only` est complet :
5 302 003 327 Ir. Référence historique du lot couplé : 5 300 012 169 (+0,038 %) ;
ce n’est pas une paire reconstruite depuis le parent immédiat. Les différences
de comptabilité sont explicites. Aucun gain CPU, comparaison temporelle globale
ou qualification de Jolt par ce profil sans contact n’est revendiqué.

## Validation retenue

Cinq catégories : 2646 nouveaux cas admissibles (2520 faces hybrides, 126
intervalles plats), 21 refus finis, 21 refus non finis, six exceptions tardives,
six quotas tardifs. Les 42 refus sont des régressions déjà présentes : 2658
nouveaux cas, 2700 vérifications citées au total, sans les compter deux fois.
Axes, signes, distances et sweeps 1/2/4 varient. Témoins indépendants vérifiés.
Les autres anciens contrats, dont les 1308 du modèle couplé, restent présents.
Rouge initial sur face hybride, puis rouge sur intervalle plat après le modèle
seul ; sorties et sources originales conservées. Aucun seuil changé.

Seulement cinq CTests par OS : motion-model-api, driven-motion,
driven-motion-api, movement-controller et lab-physics-branch. Tous passent.
Les 36 traces historiques du modèle par OS restent exactes ; les trois autres
stdout consommateurs et tous les anciens champs driven-motion sauf les deux
coûts de refus sont exacts. Les 48 parcours physiques par OS ne perdent aucun
aller ou retour acquis ; 17 CSV par OS sont entièrement identiques, dont les
16 anciens parcours complets. Toutes les références de CSV compactés sont
résolues et vérifiées avant retrait du scratch. Deux anciens pointeurs du
helper visaient l’archive précédant leur première réussite : corrigés par
empreinte vers les traces parent retenues, sans changer une mesure.

Recast direct du fitter : trois meshes épinglés, versions originales/éditées,
deux sens ; 60 requêtes/48 candidats/12 refus de route par OS, stdout exacts
face au rapport de support. Ce rejeu ne démontre pas des arrivées Recast.
Quatre revues Clang strictes/cognitives passent au seuil inchangé ; premier
lint refusé sur induction flottante et multiplication de fixture conservé.
Format des deux seuls headers propre, tests sous 600 lignes (522).
Les deux premières erreurs du helper de consolidation restent documentées ;
elles ont arrêté la qualification et n’ont déclenché aucun rejeu de navigation.
Java, Studio, autres benchmarks et Links Windows600 s ne sont pas rejoués.
Ce dernier refus reste REG-002 ; aucun passage global déduit.

![Parcours Windows observés](journeys.png)

Couleurs des courbes : échelles 0,5/1/2, même métrique normalisée et même axe
des frames ; vitesse issue des observations acquittées. Barres : vert pour
aller-retour, orange pour aller seul, gris pour aucun aller. Historique=parent,
Composé=candidat Windows. La figure a été inspectée.

Les commandes, snapshots, empreintes binaires, logs, profil et scripts bornés
sont dans `evidence.tar.xz`, indexés/vérifiés par `archive.json`.
`qualification.json` porte les comparaisons et `storage.json` le cycle de vie.
Le scratch Windows est archivé/vérifié puis retiré, arbres configurés conservés.
Le contrôle final Linux trouve déjà son scratch absent (zéro fichier) ; les
phases achevées ont été copiées auparavant. Ce constat final ne prouve pas
la rétention historique intégrale de `/tmp` ni une contraction du VHD.
Réutiliser les arbres configurés et le scope explicite `poll-consumers` de la
politique archivée avec `tools/test/development.py --policy <policy.json>`.
Le parcours ciblé est `rgn.lab-physics-branch --ground-terminal-journey
<sortie> <mode> <index> <barrier> 64 8` ; le corpus fitter utilise
`rgn.driven-motion --recast-support test/fixtures/recast-v1.6.0`.

Suite : isoler le nouveau refus avec témoin soutenu depuis sa capture actuelle,
puis les refus sans témoin, support et certificat. Le solveur reste borné,
sans garantie de complétude pour un provider opaque. Compteur128/222 inchangé,
cases composites, ARCH-001 et KIN-001 ouverts.
