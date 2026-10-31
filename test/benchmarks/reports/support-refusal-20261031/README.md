# Ground : classifier les quatre refus de support

ARCH-001/KIN-001. Expériences commencées le31 octobre, consolidées le1 novembre
2026, parent `73a1289b1`. Diagnostic ciblé ; aucune modification de production
ou de réglage intégrée. Les quatre parcours restent des échecs, sans arrivée
supplémentaire. La qualification datée des48 cas reste21/48 allers-retours Windows,
19/48 Linux ; ce lot ne rejoue que les quatre refus concernés.

| Capture identique sur les deux OS | Jambe / tick | Évaluations natives admissibles | Supportées dans le corridor / surface complète | Proposition cinématique valide |
| --- | ---: | ---: | ---: | ---: |
| barrier-linear-2 | 0 / 332 | 1 | 0 / 0 | oui |
| barrier-linear-5 | 1 / 290 | 49 | 0 / 0 | non |
| barrier-linear-6 | 0 / 327 | 49 | 0 / 0 | non |
| barrier-spline-11 | 0 / 104 | 182 | 0 / 0 | non |

Les281 évaluations admissibles sont un nombre d’appels observés, pas281 contrôles
ou réponses distincts. Les contrôles inactifs peuvent donner des doublons.
Chaque source reste contenue et sa corde immobile permise. Tous les endpoints
natifs admissibles observés sont refusés, même en requête ponctuelle, dans le
corridor et dans la surface baked complète. Les sondes à XY fixe restent permises
(281/281), celles à hauteur fixe sont refusées (0/281). Ces contre-factuels
interrogent seulement la géométrie ; aucune pose n’est projetée ou appliquée.

Élargir seulement le corridor n’admettrait donc aucun de ces échantillons.
Cela ne prouve ni l’impossibilité physique de chaque état, ni l’absence d’un
autre contrôle admissible : le témoin suivant montre justement la différence.

## Un témoin physique qui manque au fitter

À la première capture, le contrôleur cinématique existant propose
`(-0.167883173,0.985773504,0.001755980)`. Sa version à un pas et son parcours
de prédiction donnent le même candidat. Aucun des deux ne prouve la réponse
Jolt : celle-ci est ensuite mesurée séparément, depuis la même branche fermée.

Dix propositions exploitent la carte linéaire orthogonale explicite de cette
fixture : projection sur ses trois actuateurs actifs, avec/sans compensation
passive de gravité et cinq amplitudes étudiées. La compensation est une
proposition, pas une prédiction analytique des contacts ou du clamp de force.
La formule et les paramètres appartiennent au scénario/servo existants ;
les constantes d’étude restent dans la source diagnostique archivée.

Sur chaque OS, sept propositions passent réellement **les deux portes** :
violation dynamique native exactement nulle et corde physique permise par le
support original. Par exemple, sans réduction d’amplitude, la proposition
compensée donne les contrôles
`(-0.167883173,0,0.985773504,0,0,0,0.078157105)` et l’endpoint prédit
`(0.742970705,0.052602157,0.024149448)` ; la source est
`(0.745593905,0.037199445,0.024121999)`. Le contrôle est normalisé et la
prévision physique vient du vrai backend, pas de `position += velocity*dt`.

Ce sont des témoins isolés d’un pas, jamais appliqués, sans permission de retry,
publication, progression ou arrivée. Ils ne prouvent pas une continuation sûre.
Le cas est un contre-exemple faisable à la couverture de recherche courante,
alors que la grille historique à730 évaluations n’avait aucun témoin soutenu.
Les trois autres captures n’ont pas de proposition cinématique valide dans
les deux parcours essayés ; cela ne démontre aucune infaisabilité universelle.

Les dix prévisions supplémentaires coûtent20 crédits d’épisode dans la première
capture par OS (intégrations et opérations de branche), conservés dans le même
ledger :88431→88451. Les autres métriques restent identiques ; les trois autres
captures ne dépensent aucun crédit supplémentaire. Les64/8 pas de la politique
terminale et le plafond81 920 000 restent inchangés. Aucune hausse de budget,
gravité retirée, marge réduite, vitesse injectée ou changement silencieux de mode.

## Composition et validation

Cinq contrôles distincts portent sur les mêmes observations : source valide,
admissibilité dynamique, endpoint/corde, surface complète indépendante, sondes
XY/hauteur. Les propositions cinématiques et physiques ajoutent un contrôle
positif qui empêche d’assimiler un refus de recherche à une impossibilité.
Trois échelles, deux orientations/sens et modes linéaire/spline restent ceux
des quatre reproductions ; aucune règle de production n’utilise leurs identités.

Quatre variantes d’observation ×4 captures ×2 OS :32 rejeux, puis huit rejeux
finaux après restauration. Tous les CSV physiques sont exactement ceux du
parent ; mesures exactes sauf les20 crédits diagnostiques explicités. La phase
finale retrouve aussi les logs originaux octet pour octet après normalisation
CRLF. Un seul CTest, `rgn.lab-physics-branch`, passe dans chacune des dix cohortes
qualifiées ; ce ne sont pas dix contrats distincts. Aucun Native général, C/Java,
Studio, benchmark, Recast ou profil CPU n’est relancé pour ces probes.

Les observateurs temporaires empruntent rollout, profil, oracle et source ;
ils ne retiennent pas le World et ne possèdent aucune autorité d’exécution.
Les checkpoints du contrôleur sont restaurés avant retour. Le provider explicite
utilise la même construction Ground ; `debugSurface` capture son maillage complet
pour une inspection indépendante, avec déviation inchangée et cap égal à son
nombre réel de triangles. Ce cap diagnostique ne remplace pas le budget ni le
certificat live du plan. La copie complète est O(V+T+P) et possédée par la fixture.
Les F lectures d’observation ajoutent O(F) appels d’oracle ; coût géométrique,
allocations et sorties restent distincts des crédits d’intégration.

Les quatre headers expérimentaux sont conservés par phase dans les preuves,
puis restaurés exactement contre Git. Aucun code de navigation, interface,
ABI, convention ou test permanent modifié dans ce lot. Aucun port nouveau n’est
justifié par ces seuls résultats ; réutiliser les propriétaires existants.
La revue porte sur cette composition diagnostique, pas l’architecture entière.

## Restauration : un binaire périmé détecté

La première restauration Windows a remis le contenu original avec un ancien
horodatage. Ninja n’a rien reconstruit ; le test Lab passait encore, mais le CLI
émettait les marqueurs temporaires et dépensait88451 au lieu de88431 crédits.
Cette phase est exclue de la qualification finale. Son échec est conservé.

Les quatre timestamps restaurés ont ensuite été avancés, sans changer le contenu.
Windows `restored-rebuilt` compile effectivement Lab et retrouve les quatre
sorties parent. Linux `restored`, déjà en cours, compile aussi Lab et retrouve
les quatre sorties ; il n’est pas relancé. Les sources sont identiques à Git et
les images finales n’émettent aucun marqueur temporaire. Cache et arbre configuré
conservés, aucune copie de SDK ni nettoyage global. Un hash de source et un
CTest vert ne prouvent pas seuls que le binaire a été recompilé depuis ce hash.

![Quatre frontières de support](support.png)

Gris : triangles bas de la capture native ; les surfaces hautes sont masquées
uniquement dans cette vue XY. Bleu : huit dernières frames réelles. Vert : source
admise. Rouge : première réponse native admissible mais refusée par le support.
Violet : témoin physique isolé vérifié. Coordonnées normalisées par l’échelle,
même largeur et rapport d’axes sur les quatre panneaux. Figure inspectée.

`qualification.json` porte les comparaisons. Sources des probes, commandes,
logs, maillages, identité des images et scripts sont dans `evidence.tar.xz`,
vérifiés via `archive.json`. Les gros textes sont compactés sans perte et les
CSV identiques référencent leur contenu parent ; aucune copie de SDK/binaire.
Scratch borné à8MiB, retrait du seul propriétaire après vérification ; voir
`storage.json`. Un scratch Linux déjà absent au contrôle final ne prouve pas
la conservation historique de tout `/tmp`.

Suite : corriger génériquement le cas avec témoin physique non présent dans la
grille, avant d’ajouter des sondages. Examiner une préparation guidée par
l’objectif en réutilisant le noyau numérique partagé ; c’est une piste à tester,
pas un correctif livré. Puis examiner la continuation/braking avant les trois
autres refus, sous la vraie branche physique. Le certificat terminal Linux
reste distinct. ARCH-001/KIN-001 ouverts ; compteur128/222 inchangé.
