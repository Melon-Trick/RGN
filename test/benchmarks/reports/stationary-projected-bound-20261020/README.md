# Séparation projetée des corps immobiles — 20 octobre 2026

Le filtre large des cordes stationnaires ne distinguait que les trois axes
cartésiens. Des corps nettement séparés d'une diagonale, mais présents dans sa
boîte, consommaient donc les crédits de vérification précise. Une route libre
pouvait épuiser son budget avant d'être proposée. Le correctif ajoute un
certificat géométrique partagé, sans changer rayons, réserves, quotas ou défauts.

Le noyau `framework/math/projected_line_separation.h` reçoit quatre valeurs
primitives : deux extrémités, un centre et le rayon complet déjà calculé par le
consommateur. Dans un plan cartésien, il prouve strictement
`cross² > rayon² × norme²` par les intervalles sortants existants. La distance à
la droite projetée minore celle au segment 3D entier. Une preuve positive suffit
donc à écarter la paire ; une tangence, un arrondi incertain, un débordement ou un
environnement flottant incompatible conserve le prédicat précis et sa politique
de contact. Le choix approché du plan ne décide jamais de la sécurité.

Le service reste pur, sans allocation, callback, cache ni dépendance à un monde.
Temps et mémoire auxiliaire **O(1) par paire** ; pour C cordes et B corps, le
parcours reste **O(C×B)**, comme son pire cas précis. Il réduit des faux candidats,
sans amélioration asymptotique ni promesse de gain CPU. Le proposant natif, son
fitting et le support retenu Studio composent le même contrat de corde.

## Cinq catégories de validation

1. **Arithmétique et frontières.** 30 000 paires primitives, dont 27 978 preuves
   positives confrontées au prédicat dyadique exact indépendant ; 36 poses et
   échelles de contact, tangences et voisins ULP, directions dégénérées, valeurs
   extrêmes, NaN/infinis et environnements d'arrondi/FTZ/DAZ. Le test mathématique
   isolé passe Memcheck : deux allocations de démarrage libérées, zéro erreur et
   zéro octet retenu. Cela ne constitue pas un audit mémoire du SDK entier.
2. **Budget du proposant.** 288 variantes C++ combinent échelle, rotation, plan,
   translation, sens/ordre et rayons. Le rouge natif est conservé. Avec un seul
   crédit précis disponible, la route directe conserve ses deux extrémités :
   deux visites larges, zéro vérification précise, un appel terrain et aucune
   expansion ni mémoire retenue. Aucun nom de scène ou réglage particulier
   n'intervient dans le code de production.
3. **Quotas retenus et concurrence.** Les anciens tests de quota utilisaient une
   diagonale libre désormais prouvée par le filtre large. Cette géométrie reste
   testée sans consommation précise ; une vraie tangence binaire remplace le
   faux candidat pour vérifier consommation, refus cumulatif, provenance typée,
   concurrence et changement de phase. Plafonds, nombre de requêtes et workers
   sont conservés. Les deux refus intermédiaires et leurs corrections de fixture
   restent dans les preuves ; aucun comportement de production n'est adapté aux tests.
4. **Transports et consommateurs.** Windows couvre les 47 contrats par union
   explicite du passage initial 46/47, du contrat Editor réparé et des contrôles
   finaux. Linux reprend les 47 contrats après reconstruction du cache persistant.
   Gradle réutilise sa compilation pour FFM et publication. Les 72 nouveaux cas
   C/Java et les 216 anciens conservent compteurs et coordonnées binary32 ; la
   comparaison utilise la sortie C complète, car JUnit tronque les diagnostics.
   Les 72 nouveaux cas concordent aussi entre les quatre ports Windows/Linux.
   Les revues Clang 22 portent sur le propriétaire mathématique et deux unités
   consommatrices, sans prétendre à une conformité globale. ABI, API publique et
   configuration restent inchangées.
5. **Grands replays et anciennes performances.** Six replays Windows sans la
   nouvelle permission de préparation passent la comparaison individuelle et
   l'audit physique : le cas avant passe de 49 à 61 états terminaux, toujours
   26 arrivées ; les cinq autres conservent leurs comptes. Les replays ordonnés
   Linux et le profil final sont consignés dans `qualification.json`. Les 21
   binaires de benchmark sont identiques entre SDK complet de référence et
   candidat : aucune nouvelle comparaison relative n'est nécessaire pour ces
   programmes inchangés. Leurs **21 plafonds/contrats absolus passent** dans le
   passage isolé ; les anciens refus restent dans leurs rapports datés.
   Ces benchmarks ne mesurent pas toutes les voies
   de guidance modifiées.

Chaque cellule compare référence et candidat du même OS, sur 3 600 pas. Les
colonnes ont des permissions différentes et ne constituent pas une comparaison
entre plateformes. Les événements d'arrivée restent 26/15/21 selon l'ordre.

| Ordre | Windows, sans préparation ordonnée | Linux, préparation ordonnée |
| --- | --- | --- |
| Avant | 49 → 61 terminaux | 49 → 61 terminaux |
| Inversé | 52 → 52 | 23 → 23 |
| Mélangé | 55 → 55 | 25 → 25 |
| Avec fin de cohorte | 64 → 64 pour les trois ordres | avant 64 → 64 ; inversé 23 → 23 ; mélangé 25 → 25 |

Sur le cas avant Linux, le groupe préparé est publié après 4 226 pas physiques
et trois pas de freinage, sous les 8 192 crédits partagés inchangés. Les groupes
inversé/mélangé restent refusés ; leurs résultats inférieurs au mode sans cette
permission demeurent une limite connue, déjà conservée dans le rapport précédent.

![Observations natives du cas avant Windows](progress.png)

Gris : trajectoires natives ; cercle : état terminal observé ; croix : état non
terminal. Même horizon et mêmes axes. Le verdict natif reste `failed` des deux
côtés. Un état au repos après un échec ne devient pas un événement d'arrivée.

Le [flamegraph du SDK final](flamegraph.svg) couvre les 3 600 pas, installation et
écriture du JSON comprises : 3 166 échantillons à 49 Hz, aucune perte ni pile
inconnue, comportement natif exactement conservé hors temps muraux. Les parts
inclusives sont 30,92 % pour `MovementController::makeIntent` et 16,39 % pour
`PositionSampling::sample` ; elles peuvent se recouvrir. Le support stationnaire
représente 13,33 % des feuilles échantillonnées. Le filtre projeté est inline :
l'absence de symbole distinct ne mesure pas un coût nul. Ces observations
orientent la revue des boucles communes de prévision et de support, sans établir
un gain CPU entre versions.

Le premier profil à 199 Hz perd 112 échantillons dans cinq paquets et ne qualifie
pas ces parts. Le tampon agrandi est refusé par les permissions du noyau. Ces
deux tentatives restent conservées ; la reprise à 49 Hz utilise le tampon admis,
sans modifier les limites système ni les réglages de navigation.

## Preuves, reprise et limites

`qualification.json`, les manifests et `evidence.zip` conservent recettes,
empreintes, sorties natives, échecs intermédiaires et reçus finaux. Le redémarrage
de WSL a effacé les anciens fichiers `/tmp` : le premier passage Linux annoncé
dans la sortie de l'outil ne vaut pas reçu conservé. La qualification Linux
utilise sa reprise complète dans `build/Linux/editor-headless`. La référence
native reconstruite à partir des quatre consommateurs du header original
retrouve l'empreinte de l'archive complète antérieure ; aucun checkout supplémentaire.
Le premier journal Memcheck a été écrasé par son runner : il ne fonde aucun nombre
d'allocations ; le reçu isolé final utilise un journal distinct. Le premier replay
Windows refuse au chargement faute de DLL sur son `PATH` ; la recette finale
conserve le même SDK et retrouve les dépendances MinGW existantes.

La politique datée reste avec ce rapport pour rejouer le périmètre composé,
sans ajouter deux scopes permanents redondants au catalogue de développement :

```text
python test/benchmarks/reports/stationary-projected-bound-20261020/verify.py
python tools/test/development.py --policy test/benchmarks/reports/stationary-projected-bound-20261020/development-policy.json --scope stationary-projection --build <build-Windows> --publication
python tools/test/development.py --policy test/benchmarks/reports/stationary-projected-bound-20261020/development-policy.json --scope stationary-projection-headless --build <build-Linux> --publication
```

La distinction entre filtre certifié et décision précise suit le principe des
[prédicats adaptatifs de Shewchuk](https://www.cs.cmu.edu/~quake/robust.html) ;
notre certificat de droite projetée est implémenté dans le noyau existant,
sans importer sa bibliothèque ni prétendre reprendre ses algorithmes.

Les neuf grands refus Ground restent ouverts. Les corps garés, sous-régions,
réussites individuelles, crédits cumulatifs et refus exacts restent à préserver
pour poursuivre réparation/invalidation et progression collective. Aucun gain CPU
global, progrès universel, session GUI interactive ou clôture d'ARCH-001 n'est
revendiqué. `remaining` reste à 108/212 ; CBS borné reste livré dans son périmètre accepté.
