# Préparation collective Ground possédée

Lot PLAN-001 / ARCH-001, parent `06ea17d8`, 21 octobre 2026.
Le propriétaire C++/C/Java (ABI 1.137) capture toutes les entrées avant les
callbacks et compose les ports existants : ordonnancement borné, producteur
spatial conditionnel et certificat continu. C/Java transportent les valeurs ;
aucun algorithme n'est recopié. Les crédits restent cumulatifs, les attentes et
occupations finales sont des vues logiques sans copie des prévisions.
Le candidat extrait conserve son propriétaire indépendant.

Ce lot qualifie cette préparation publique, sans publication/exécution collective
Studio. Les neuf grands refus Ground restent ouverts. Aucun défaut, budget,
seuil de benchmark, corps ou contrôle de collision n'est relevé/affaibli.
Le [contrat public](../../../../docs/stationary_cohort_preparation.md) décrit
les capacités, permissions, ressources, erreurs et limites.

## Contre-exemple et réparation générale

La première capture imposait clearance >= rayon du profil : les trois entrées
réelles étaient refusées avant recherche, alors que le producteur privé du même
SDK réussissait. Les valeurs capturées sont rayon/profil 0,3000000119,
clearance 0, tolérance d'arrivée 5 et précision 0,25, état au repos valide.
Le contrat `MotionPlan` permet une clearance supplémentaire nulle sur un Ground
déjà érodé pour le profil. Le correctif accepte ce complément fini non négatif ;
le consommateur doit fournir l'oracle compatible. Le corps de réservation reste
au moins aussi grand que le profil et la marge demandée reste inchangée.

Le rouge natif et les deux replays publics refusés sont conservés dans `failed/`.
Les variantes vérifient quatre rapports clearance/profil, échelles, rotations et
ordres ; les callbacks contrôlent la valeur exacte transmise au terrain. Aucune
identité de scène ni exception de fixture ne participe à la décision native.
Une campagne Linux antérieure a été explicitement interrompue après découverte
du défaut ; son échec d'interruption est conservé, sans le compter comme passage.

## Cinq catégories de qualification

1. **Capture et durée de vie.** Toutes les entrées, profils, modes et contrôles
   sont figés avant le premier callback, qui tente de modifier les originaux.
   Un candidat extrait rejoue exactement sa prévision après destruction du
   résultat collectif et des entrées ; sa dernière destruction libère source et
   ledger. Reçus, ordre, état initial et occupation complète sont vérifiés.
2. **Géométrie, refus et ressources.** 192 variantes C++, huit plafonds mémoire,
   contrôles initiaux/finaux cumulatifs, sources périmées, annulation, échéances,
   exceptions et refus sans résultat partiel. Corps mobiles inconnus refusés.
   La recherche finie d'ordres reste incomplète ; un refus n'est pas une preuve
   d'impossibilité MAPF.
3. **Parité C++/C/Java.** 96 configurations C et 96 Java par plateforme ; records
   ABI compilés, stride étendu, capacité bulk sans préfixe, contrôle de source,
   fermeture indépendante et exception hôte conservée comme cause. ABI mineure
   1.137, huit slots ajoutés sans changement de préfixe, table 4 632 octets.
4. **Consommateurs et comparatifs.** 80 contrats Windows et 80 Linux, suite Java
   FFM/Spotless/Javadoc/publication par plateforme, corpus Recast édité aller/retour,
   anciens réservations/CBS/MAPF/Studio passent. Quatre contrats Windows finaux
   reprennent le test de durée de vie renforcé ; Linux contient cet état final.
   Les 21 clients de benchmark référence/candidat sont identiques octet par octet
   et leurs 21 contrats absolus passent. Les neuf comparaisons historiques
   conservent tous les faits hors les champs CPU explicitement exclus par leur
   contrat ; les refus antérieurs sont conservés, sans arrivée collective gagnée.
5. **Architecture, mémoire et profil.** Cinq unités passent Clang/tidy et revue
   cognitive ciblée, puis le contrat renforcé est revu. Memcheck libère toutes
   les allocations : propriétaire C++ 18 036/18 036, C11 9 754/9 754,
   certificat 10 048/10 048, zéro erreur/fuite. Profil de 32 campagnes publiques
   indépendantes : 1 536 échantillons, aucune perte/pile inconnue, sorties
   ordinaires/profilées identiques. Aucun gain CPU ni audit global n'est revendiqué.

La capture est O(N log N+B+I+M+F) en temps et O(N+B+I+M+F) en stockage admis
(N membres, B corps fixes, I identifiants, M modes, F signaux). L'horizon final
est calculé une fois en O(N), puis chaque lecture d'occupation est O(1).
Le certificat conserve un scratch scalaire O(1). Les callbacks, recherches,
allocations/réclamations et géométries préexistantes gardent leurs coûts propres ;
les commentaires d'implémentation détaillent ces hypothèses et exclusions.

## Cohorte réelle Windows et Linux

Trois membres et 61 corps fixes, même SDK complet pour le propriétaire et son
témoin privé par plateforme : points/temps, état terminal, ordre et travail
conservés exactement. Pas de substitution d'objet natif expérimental.

| Mesure | Résultat |
| --- | --- |
| Prévisions conditionnelles terminées | 3 |
| Nouveaux pas physiques | 1 028 |
| Pas cumulés | 5 293 / 8 192 |
| Contrôles de certification cumulés | 70 018 / 100 000 |
| Dont contrôles initiaux | 2 080 |
| Fin de l'occupation complète | 17,1333342269063 s |
| Ledger observé, Windows | 63 048 / 2 097 152 octets |
| Ledger après libération | 0 |

Le diagnostic à marge zéro est explicitement demandé. La marge demandée 0,05
conserve son refus initial après 66 contrôles, sans ordre ni prévision nouvelle.
Aucun fallback ne remplace cette permission. Le ledger observé est un checkpoint,
pas un pic global ni RSS ; callbacks, facades ABI, transports Java et géométrie
préexistante conservent leurs contrats propres. PUB-001 reste ouvert.

Les figures utilisent les occupations natives complètes, mêmes échelles XY,
corps fixes gris et une couleur par mobile ; elles décrivent la préparation,
sans représenter une exécution Studio :

![Occupation native Windows](public-cohort-windows.png)
![Occupation native Linux](public-cohort-linux.png)

Le [flamegraph interactif](flamegraph.svg) porte sur les contrats publics, pas
sur cette cohorte réelle. Parts inclusives non additives : capture 0,39 %,
préparation du mouvement 77,34 %, certificat 10,29 %, balayage partagé 6,71 %.
Ces mesures orientent l'investigation ; elles ne prouvent pas un gain CPU.

## Rejeu et intégrité

```sh
python test/benchmarks/reports/stationary-cohort-owner-20261021/verify.py
python test/benchmarks/reports/stationary-cohort-owner-20261021/verify.py --current
```

`qualification.json` contient les SHA-256 des sources normalisées, politiques,
archive et entrées. `evidence.zip` retient les logs complets, sélections CTest,
JUnit, commandes, résultats Java, sources figées, contre-exemples, recettes de
campagne, captures d'entrée, comparatifs et piles profilées. `--current` vérifie
aussi les sources/politiques et exécutables Memcheck présents dans le checkout ;
le mode sans option vérifie la preuve autonome après évolution du dépôt.
L'édition utilisateur étrangère `docs/edgn/steering.txt` est exclue.

Les recettes Windows/Linux sous `recipes/` réutilisent les arbres configurés
avec `tools/test/development.py --policy ...` et Gradle `nativeTest` ; adapter
seulement les chemins d'environnement pour une autre machine. Les chemins `/tmp`
dans les commandes sont ceux des campagnes Linux achevées, copiées ensuite dans
le dépôt. Aucun passage GUI, macOS, CPU global ou architecture globale n'est prouvé.

## Suite obligatoire

Exposer la permission/grant Studio et sa configuration persistée, capturer et
revalider les faits hôtes, composer publication atomique et exécution réservée,
puis rejouer les refus réels. Ne déplacer aucun agent garé, ne relancer aucun
quota implicitement et ne réduire aucune marge. Les neuf refus Ground restent
ouverts, ainsi que PLAN-001, ARCH-001 et l'objectif complet `remaining.md`.
