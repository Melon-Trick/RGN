# CBS : deux bornes globales de paire rejetées

PLAN-001 / ARCH-001, **4 octobre 2026**, référence `0940be11`.
Essais isolés sous contrat, maximum des bornes globales, aucun nouveau probe
physique ni PMR retenu. Calcul initial : recherche scalaire et objectifs voisins.
Variante : reconstruction exacte du rayon et dérivée entière, stratégie injectée.
Les vues immuables réutilisent le kernel d’indexation. Aucun code expérimental
ni mode public intégré ; main ne change que ses régressions utiles.

## Cinq catégories

1. **Admissibilité/optima finis** : chacune 13 692 configurations, 714 432
   horaires exhaustifs et 4 440 renforcements stricts. Tailles 2/3/4, caps 4/6,
   32 seeds, quatre quantums dyadiques (dont 0,375), offsets différents, matrices
   fermées, bornes impossibles et rayon zéro. Oracle exhaustif indépendant.
2. **Anciens consommateurs** : cinq API natives recompilées pour chaque essai :
   optima fixes/catalogues/larges, Engine et physique. Main final **CBS 11/11**.
   Les tests retenus appellent la propagation native sur dense/int64/int16 :
   **3 × 3 423 cas**, 178 608 horaires / 1 110 renforcements chacun. Contre-exemple
   permanent à 5 agents : bornes globales 3/3, optimum commun 5, somme 6 interdite ;
   matching local 4 et maximum global 3 restent admissibles.
3. **Studio** : dix scènes pour chaque essai, 12/24, aller/retour, corps/ordre/
   repère. Routes/coûts/statuts/arrivées/sécurité fonctionnellement exacts,
   dix gardes scratch chacun passent. Les huit cas à 24 restent à 1 000 000 contrôles
   et 0 arrivée. Hôte `not_simulated` ; aucun progrès universel certifié.
4. **Budgets/refus/intégrité** : 50 324/44 432 préfixes pour les essais, et
   **3 × 35 951** pour la propagation native ; charges exactes conservées.
   Refus sur scratch transitoire sans publication. Bibliothèque et runner de
   production **bit-identiques** ; vingt benchmarks qualifiés hashés identiques.
   Preuves Recast 18 / coordination 35/Java/publication/benchmarks précédentes
   rattachées par identité, aucun nouveau run élargi ni mesure CPU. Résultats
   absolus conservés 20/21, streaming inchangé en échec/inconclusif.
5. **Architecture/conventions** : contrat de borne absolue/lecture immuable,
   composition injectée de la variante, aucune géométrie copiée, agrégation
   par maximum. Tests séparés en générateur/oracle/admission/propagation/campagne.
   Calcul de borne 15 / reconstruction 9 / adaptateur 8 dans la variante ; helpers de
   tests 1 à 17, seuil 0 est un inventaire, pas un garde. Lint strict **3/3**,
   imports Java/RGN/IDE/diff passent. Refus initiaux des
   vues et includes directs gardés ; includes réparés sans changement des binaires
   de contrat. Aucun source retiré/dossier devenu vide, audit global ouvert.

| Essai | Contrôles 12 aller | Contrôles 12 retour | États 24 originaux | Décision |
| --- | ---: | ---: | ---: | --- |
| Référence |704 224|163 975|371 /198|main conservé|
| Initial |719 199 (+14 975)|165 054 (+1 079)|352 /193|rejeté|
| Dérivée entière |704 029 (−195)|164 596 (+621)|361 /195|rejeté|

Même la variante augmente les contrôles du retour à 12. Pas de gain CPU revendiqué,
ni seuil/quota/workload modifié. Les réductions de scratch ne suffisent pas.

![Ressources du premier essai](initial-resources.png)
![Ressources de la dérivée entière](integer_derivative-resources.png)

Vert : différence négative/nulle du pic scratch en octets, axes communs,
mesures natives. Le plafond des 24 masque la demande de travail au-delà du quota.

## Argument et capacités

Pour une paire fixe dont le rayon certifié vaut `r`, tout horaire réalisable possède
des accroissements `da`/`db` avec `da+db ≥ r`. Choisir `x ≤ da` et `r−x ≤ db` ; la fermeture donne
pour chaque `j` le minimum `max(tj,ta+x+Laj,tb+r−x+Lbj)`, inférieur à cet horaire.
La minimisation sur `x` fournit donc une borne globale admissible. Les coûts ont
un quantum affine commun exact ; la somme des max est discrètement convexe.
Les trous unaires futurs sont relaxés. Le rayon vient du certificat scalaire
sur les mêmes routes/minima, sans tolérance ni assimilation d’un cutoff.
Une reconstruction inconnue/impossible reste **sans raffinement**, pas `noPath`.
Les agents affectés ont leurs routes fixées ; les autres lignes initiales `−cap`
ne lient pas d’alternative ambiguë. Ces hypothèses appartiennent à la capacité
relative dyadique/holds déjà admise, pas au domaine général/arbitraire ni à
la physique hôte. La campagne finie complète cet argument, sans garantie universelle.
Deux bornes globales peuvent partager les mêmes agents en aval : maximum
seulement. La somme du matching demeure réservée aux coûts locaux disjoints.

Prochaine action : vérifier l’admission des arêtes impossibles avant clone PMR,
sous contrat partagé, refus/annulation payés ; mesurer les économies réelles.
PLAN-001/ARCH-001/REG-002 restent ouverts, aucune clôture de remaining.

Linux x86_64 Clang22.1.8 Release/libstdc++13, CMake3.28.3/Ninja1.11.1,
JDK25, CPU ; Studio/Ground/avoidance/Jolt ON, Vulkan/LAB/profiling OFF.
WSL c738208ce6e18a2b83eb3d1b52e892d73479ad5f vérifié ; référence propre
Windows et sources Git vérifiées avant les tests. Artefacts lourds .a/.o/ELF sous Linux/tmp.
Preuves/sources/scènes/logs/producteurs dans [evidence.zip](evidence.zip) :
**282 entrées**, **2499250 octets**, SHA-256
`a91cdac02f76965691b6a66b8c5e010347be788172e7be311162dc81596e1476` ; archive relue. [Manifest](manifest.json),
[résultats](summary.json), [gardes](guards.json).
Rejouer les producteurs sur 0940be11 en adaptant les chemins et en réutilisant
le build. Les deux essais sont isolés ; final-source contient seulement les
régressions intégrées. Rapports vivants sous Linux/tmp avant archivage.
