# Fitter : sortir d’un plateau couplé

ARCH-001/KIN-001, 31 octobre 2026, parent `1d027f6a5`.
Le seul refus natif conservant un témoin soutenu devient un aller-retour réel
sur les deux OS. Le sondage commun couvre maintenant des directions à deux
axes après l’échec de toutes ses anciennes phases, sous les crédits originaux.

| Matrice privée, 48 situations/OS | Parent Windows / Linux | Candidat Windows / Linux |
| --- | ---: | ---: |
| Allers réels | 26 / 26 | 26 / 26 |
| Allers-retours réels | 19 / 18 | 21 / 19 |
| Refus natifs avec témoin de grille soutenu | 1 / 1 | 0 / 0 |
| Refus d’actionnement | 24 / 25 | 23 / 24 |
| Refus de support | 4 / 4 | 4 / 4 |
| Certificat terminal refusé | 1 / 1 | 0 / 1 |

Les 19/18 anciens parcours complets gardent exactement leurs CSV, mesures et
logs acquittés, y compris les applications terminales. Aucun aller ou retour
acquis perdu, aucun plafond de pas. 20/19 CSV de suivi restent entièrement
identiques ; ce compteur ne qualifie pas à lui seul les séquences terminales.

## Contre-exemple et correction générique

Sur le nouveau refus `barrier-natural-7`, retour tick30, le meilleur contrôle
natif est throttle=0,5, steering=1, lift=1, violation=0,000111613259.
Le témoin indépendant est throttle=0,125, steering=1, lift=0,125 : six points
de grille sont admissibles et soutenus sur la même capture. Deux axes doivent
changer ensemble. Les valeurs sont des faits de fixture, jamais des exceptions
de production. L’instrumentation temporaire garde exactement le CSV parent,
puis ses deux headers Lab sont restaurés avant toute qualification finale.

Le nouveau contrat synthétique reproduit une réponse plate sur chaque axe
isolé et admissible dans un sous-espace couplé. Il échoue avec le noyau parent,
indépendamment de Jolt, des scènes, échelles ou coordonnées du monde.
Le noyau final réutilise un seul stencil dyadique pour un axe ou deux axes
distincts. Le chemin à un axe conserve ses valeurs, ordre et centre figé.
Seulement après refus de toutes les anciennes phases, les paires d’axes
essaient leurs quatre directions signées aux niveaux existants 1,1/2,1/4,1/8.
Les propositions passent le même évaluateur et sa porte native/support.

Pas de nouvelle configuration, tolérance, défaut, sweep, retry, publication
ou remboursement. Aucun changement de politique de départage sur le plateau.
Les anciens succès n’appellent pas le nouveau sondage. Le template privé borne
explicitement son sous-espace à une ou deux dimensions ; il n’introduit ni une
grille exponentielle sur les sept actuateurs, ni un nouveau mode public.
L’ancienne boucle de sondage isolée est remplacée par le helper commun.

La [publication originale de Powell](https://www.damtp.cam.ac.uk/user/na/NA_papers/NA2009_06.pdf)
et la [documentation NLopt](https://nlopt.readthedocs.io/en/latest/NLopt_Algorithms/)
ont été consultées sur les propositions quadratiques bornées et leurs limites
avec un provider non lisse. Ce correctif est un sondage fini du noyau existant,
pas une implémentation de BOBYQA et sans import de bibliothèque externe.

## Ownership, SOLID et coût

Propriétaire : `motion/models/motion_driver_search.h`,530 lignes ; même
`MotionControlEvaluator`, même résultat `MotionControlSelection`. Le helper
de stencil partage calcul et requêtes ; les phases orchestrent seulement les
axes et leur ordre. Évaluateur statiquement substituable, états locaux, aucune
allocation ou source retenue. Le driver possède limites, objectif, rollout,
crédits et dernière vérification immédiate. Les consommateurs ne changent pas.

Intent demeure le target ; Candidate le contrôle proposé. Son score ne certifie
que l’échantillon évalué, sans autoriser la publication. Admission/revalidation
et ExecutionAuthority restent chez mouvement/World ; aucun bus ou événement
ajouté au calcul pur. SRP/OCP/ISP/DIP et protocole d’erreurs/quotas conservés,
sans nouvelle hiérarchie ni branche par scène. Les limites héritées restent
ARCH-001/KIN-001 ; cette revue ne qualifie pas l’architecture entière.

Pour D=7 champs, L=4 niveaux déjà existants : ≤4L·D(D−1)/2=336 évaluations
supplémentaires. O(LD³) copies/arithmétique et O(D) stack pour le sondage,
aucune allocation/rétention propre ; coûts du provider, callbacks, intégration
et libération exclus. Les modèles partagés gardent leur scratch O(D²).
Le préfixe entièrement refusé pour S=1 est ≤205+180+56+43+336=820 appels,
sous la borne conservatrice préexistante2233. Même budget utilisateur effectif,
chaque évaluation consomme ses crédits cumulés ; aucune amélioration asymptotique
ni réduction de travail pour les refus n’est revendiquée.

Deux refus `reserved_work kind=0` passent de2880 à4560 intégrations chacun,
avec actual=reported et état préservé. Tous les autres anciens stdout des quatre
consommateurs restent exacts. Le profil Callgrind complet de driven-motion
historique mesure5 304 241 546 Ir, contre5 302 003 327 dans le parent conservé
(+0,042 %), avec ces deux coûts supplémentaires explicites. Les binaires et
sorties des deux profils sont conservés dans leurs rapports ; pas de paire
reconstruite ni comparaison CPU temporelle ou performance Jolt déduite.

## Qualification ciblée

762 nouveaux cas :756 admissibles sur les21 paires d’axes, trois amplitudes,
quatre combinaisons de signes et sweeps1/2/4 ; trois exceptions originales et
trois quotas tardifs sans remboursement. Les21 refus finis et21 non finis existants
complètent cinq catégories :804 vérifications citées, dont42 régressions déjà
présentes, sans les compter comme nouvelles. Les autres suites du noyau restent
actives, dont les2658 cas ajoutés dans le parent. Les36 traces historiques du
modèle par OS sont exactes ; seul le résumé des nouveaux cas s’ajoute à sa sortie.

Cinq seuls CTests par OS : motion-model-api, driven-motion, driven-motion-api,
movement-controller et lab-physics-branch. Puis modèle seul après trois casts
explicites de fixture, sorties entièrement identiques au passage précédent.
Quatre revues strictes/cognitives finales passent, seuil25 inchangé ; format
des deux seuls headers propre, test563 lignes. Rouge initial, refus Clang des
promotions implicites de fixture et première erreur de quoting du lanceur sont
conservés. Le premier lancement a exécuté les cinq consommateurs parent sans
instrumentation ; il reste une référence, pas le probe Lab annoncé ensuite.
Aucun échec de navigation n’est remplacé par un rejeu opportuniste.

48 parcours réels par OS,2048 updates/jambe et81 920 000 crédits conservés.
`barrier-natural-7` termine en731 updates sur les deux OS, repos réel observé
aux deux destinations. Sous Windows seulement, le certificat de repos de
`barrier-natural-4` devient admissible et le retour termine en714 updates ;
Linux conserve son refus à665. Le suivi de ce cas a un CSV identique, mais
les étapes terminales supplémentaires sont dans le log acquitté.

Recast du fitter : trois meshes épinglés, snapshots originaux/édités et deux
sens ;60 requêtes/48 candidats/12 refus de route par OS, stdout exactement
conservés. Aucune arrivée Recast ou qualification Java/Studio/benchmark global
déduite. Links Windows600 s reste sous REG-002 et n’est pas rejoué.

![Parcours Windows observés](journeys.png)

Courbes : échelles0,5/1/2, avance et vitesse normalisées, même axe de frames.
Barres : vert=aller-retour, orange=aller seul, gris=aucun aller ; parent puis
candidat Windows. Les observations acquittées remplissent chaque frame,
applications terminales comprises. Figure générée par le renderer du dépôt et
inspectée ; aucune trajectoire synthétique.

`qualification.json` contient les comparaisons et empreintes. Sources, sorties,
profils et scripts ciblés sont dans `evidence.tar.xz`, indexés/vérifiés via
`archive.json`. Les références de CSV compactés sont toutes résolues par contenu.
`storage.json` porte le retrait du seul scratch possédé, sous16MiB planifiés,
sans SDK/worktree/binaire dupliqué. Arbres configurés et références conservés.
Le contrôle Linux final ne démontre pas une rétention historique complète de
`/tmp` si ce scratch a déjà disparu ; seules les phases copiées sont qualifiées.

Rejouer avec `tools/test/development.py --policy <policy.json> --scope
poll-consumers`, ou `poll-model` après modification de fixture seulement.
La politique et les commandes exactes sont archivées. Parcours affecté :
`rgn.lab-physics-branch --ground-terminal-journey <sortie> 8 7 1 64 8`.

Suite : examiner les quatre refus de support depuis leurs captures actuelles,
en séparant admissibilité native et corde corporelle ; certificat Linux
distinct. Les23/24 refus natifs n’ont pas de témoin soutenu dans cette grille
finie, sans preuve d’infaisabilité ni de complétude du fitter. Pas de nouvelle
phase de recherche sans contre-exemple faisable. Physique publique, perturbations,
dense et parités restent ouverts. Compteur128/222 inchangé.
