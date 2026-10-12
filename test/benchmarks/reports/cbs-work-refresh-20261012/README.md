# CBS livré : attribution actuelle du travail

12 octobre 2026, source `da756607`, Windows MinGW GCC 13 Release. Les trois
aperçus natifs sont rejoués à **zéro pas simulé**, sous les réglages originaux
des scènes : 1 000 000 unités, 4 096 états, 64 MiB, exact ou borné 1,25.
Ce lot mesure les charges ; il ne livre aucune optimisation du solveur.

## Mesures et comparaison

| Aperçu à 24 agents | Travail | États admis | Résultat |
| --- | ---: | ---: | --- |
| Aller, gabarits mixtes, exact | 1 000 000 | 706 | `budgetExceeded` |
| Retour, repère transformé, exact | 1 000 000 | 577 | `budgetExceeded` |
| Retour, ordre inversé, borné 1,25 | 547 194 | 199 | Catalogue admis |

Tous les champs des rapports, sauf les durées dont les noms finissent par
`_ms`, `_us`, `_ns`, sont identiques aux replays sans observateur du
[lot incrémental](../incremental-edge-relaxation-20261012/README.md).
L'identité SHA-256 du runner de référence et de chaque entrée est vérifiée
avant la comparaison ; ces exécutions antérieures ne sont pas présentées
comme de nouveaux replays. Les trois exécutions observées sont nouvelles.

Les lectures réussies du cache booléen relatif représentent respectivement
271 807, 243 256 et 118 046 charges. Le parcours des groupes disjoints représente
219 437, 162 143 et 61 459 charges. L'indexation du cache de bandes ne cible
donc pas les principaux postes actuels : ses lectures représentent 2 243
unités sur l'aller mixte exact.

Un second observateur privé sépare les deux calculs de bornes de ce cas mixte :

| Phase | Appels | Travail | Paires sans conflit | Certificats demandés | Paires déjà utilisées |
| --- | ---: | ---: | ---: | ---: | ---: |
| Borne initiale | 725 | 431 207 | 114 137 | 5 030 | 737 |
| Borne propagée | 600 | 256 325 | 94 784 | 4 188 | 560 |
| Hors calculs de bornes | — | 312 468 | — | — | — |

Les bornes consomment **68,7532 %** du travail. Sur leurs 219 436 paires dont
la décision est terminée, 208 921 sont sans conflit (**95,21 %**). Le parcours
admet 219 437 charges : la dernière admission peut précéder une interruption
pendant l'oracle, avant qu'une décision soit enregistrée. La borne initiale
compte une normalisation et dix-sept certificats infaisables ; la propagée
n'en compte aucun. Aucun doublon de paire entre passages n'est démontré par
ces seuls compteurs ; leur réutilisation reste à concevoir et à tester.

## Cinq catégories de validation

1. Deux aperçus exacts : rapports fonctionnels identiques, refus et ressources
   retenus. Ce périmètre ne qualifie pas les huit grands exacts.
2. Un aperçu borné : catalogue et routes identiques. Zéro pas ne constitue
   aucune nouvelle arrivée physique ; les 216 arrivées historiques restent
   une preuve distincte.
3. Conservation du travail : somme des sites égale au compteur public dans
   les trois aperçus, aucun site perdu ; seconde décomposition exclusive égale
   au même million, rapport fonctionnel complet identique.
4. Admission et observation : neuf traces comparées avec/sans observateur
   (quotas 0/1/7, acceptation/refus/exception hôte), cinq refus configurés ou
   entrants par annulation/échéance, ordre admission puis observation ; 134
   sites dont six débordements explicitement comptés et 32 admissions répétées.
   Aucune allocation du sink pendant les admissions et les enregistrements.
5. Présentation : cinq tests du renderer partagé ; dix-huit variantes de
   packages/séparateurs et une légende échouent avant et passent après. Les noms sans package
   propriétaire restent « autres » et les relevés incomplets sont refusés.
   Les deux figures sont générées depuis les rapports natifs et inspectées.
   Le sous-titre par défaut ne présume plus une plateforme ou dix scènes.

L'observateur de sites réutilise, à l'identique, les quatre headers du
[contrat diagnostique retenu](../cbs-injected-profiles-20261004/README.md).
Le wrapper appelle l'admission originale avant le sink ; le reporter écrit
après destruction du verrou. Le profil de phases est privé, synchronisé par
le thread du preview, sans certificat ni décision réinjectée dans le solveur.
Les compteurs supplémentaires ne sont pas facturés à la PMR produit : ces
runs ne qualifient ni la durée CPU, ni le RSS, ni un gain mémoire.

La correction livrée concerne uniquement le renderer : classement des
packages CBS actuels, configuration de la légende et distinction aperçu/arrivée.
Les headers et binaires instrumentés restent sous `build/`, exclus de main.
Les binaires de production sont vérifiés inchangés après les deux compilations.
Les contrôles C++ utilisent GCC 13 ; aucune nouvelle qualification sanitaire,
ABI, C/Java ou multiplateforme n'est revendiquée.
Le scope d'outillage est exécuté via `tools/test/development.py --scope tools`.
Son premier run refuse la création de fixtures dans le Temp du sandbox ; le
deuxième utilise un Temp sous le workspace mais refuse onze variantes faute
de Ninja dans le PATH. Le troisième, avec le Ninja du build configuré, passe
**155/155**, sans changement de tests. Les trois reçus sont retenus ; les refus
environnementaux ne constituent aucun succès.

## Suite et budget automatique

Prochaine action : comparer une réutilisation des informations de conflit
entre les deux passages, sous un contrat de snapshot et de normalisation
explicite ; conserver un oracle physique exhaustif, les interruptions et les
caps initiaux. Un certificat partiel ou une identité périmée ne doit jamais
servir de preuve de clearance ou d'optimalité.

Demande utilisateur du 12 octobre : un budget automatique explicite peut
adapter le travail à la demande dans des plafonds de temps et de mémoire
choisis publiquement par l'utilisateur. Des plafonds élevés sont compatibles
avec cet objectif. Le mode n'est pas encore implémenté ; ni les defaults ni
les scènes de référence ne sont augmentés. Une future qualification devra
séparer efficacité à quotas constants et taux de résolution sous budget
adaptatif, avec parité C++/C/Java/Studio et configuration du schéma partagé.
Le nombre d'agents seul ne prédit pas le travail : le CBS original décrit
une recherche de haut niveau exponentielle en nombre de conflits.
[Article des auteurs](https://ojs.aaai.org/index.php/AAAI/article/view/8140/7998).

Un diagnostic supplémentaire utilise le runner livré, sans observateur, sur
la copie du mixte exact : **10M / 32 768 états / 64 MiB**. Il admet 7 953 états,
consomme 10 000 000 unités et 14 952 064 octets de recherche, puis refuse au
quota de travail ; aucune route n'est publiée. La scène originale reste
identique par SHA-256. Contrairement au diagnostic antérieur à 4 096 états,
le plafond d'états ne bloque plus ce préfixe. Augmenter les deux quotas reste
insuffisant pour résoudre ce cas à 10M. La capacité de certains caches dépend
aussi de `maximumNodes` ; ce changement ne mesure donc pas l'effet du seul
quota de travail. Un run unique, zéro pas, ne qualifie aucun gain CPU ni arrivée.

## Preuves et rejeu

[Synthèse](summary.json), [inventaire SHA-256](manifest.json),
[sources privées, entrées, rapports et logs](evidence.zip).
Extraire l'archive sous `build/cbs-work-refresh-20261012` dans un checkout
`da756607` avec le build Release Studio configuré. `build.py` fige la référence,
puis `replay.py` vérifie les identités du lot incrémental retenu ;
`phase_build.py`/`phase_replay.py` construisent et comparent le profil détaillé ;
`control_checks.py` vérifie les admissions. Les copies `reference/` ne sont
jamais écrasées. `visual_checks.py` tourne dans le runtime Linux de
visualisation, conserve ses fichiers sous `/tmp` puis copie les sorties.
`higher_budget.py` produit uniquement le diagnostic à quotas supérieurs,
avec des entrées et sorties séparées des références originales.

![Charges par propriétaire](work.png)

Chaque charge apparaît une fois : certificats physiques, contraintes, cache
relatif, bornes/sélection et autres. Vert : aperçu admis ; rouge : refus au quota.

![Passages de bornes et paires parcourues](phases.png)

À gauche : charges exclusives des phases. À droite : décisions terminées des
paires, réparties entre absence de conflit, certificat demandé et agent utilisé.
