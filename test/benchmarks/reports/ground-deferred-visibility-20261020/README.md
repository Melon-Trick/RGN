# Visibilité différée Ground — qualification ciblée

20 octobre 2026 — PLAN-001 / ARCH-001. Base livrée `a2c7dfae`.
**Cinq catégories qualifiées ; intégration retenue.** Ce dossier ne clôt aucune case de `remaining` ni aucun des neuf grands refus Ground.

Le proposant matérialisé reste le défaut du schéma partagé. Un choix explicite
`deferred` utilise une représentation implicite sous `RouteGraphView` et le
**même noyau LPA*/D***. Les arêtes inconnues ne sont que des hypothèses de recherche :
toutes les cordes retournées doivent passer l'oracle complet corps/terrain.
Une paire refusée disparaît dans les deux sens avant réparation des prédécesseurs.
Il n'y a ni copie de solveur dans Java, ni bibliothèque de recherche ajoutée.

Le mode est exposé C++/C/Java/Studio, ABI additive 1.135 et scène7. L'ancien
préfixe C de 56 octets garde le défaut ; une allocation ancienne n'est jamais
lue comme la nouvelle structure de 64 octets. Les capacités CPU reverse LPA et
D* Lite sont explicites ; batch/Vulkan restent disponibles en mode matérialisé,
et sont refusés sans fallback pour le mode différé.

Pour V sommets/U paires évaluées/B corps : O(V²) octets de visibilité et O(V)
d'état de recherche, O(V²) calculs de distances initiaux, O(U B) visites géométriques
plus callbacks. Chaque rangée implicite coûte O(V) ; les réparations peuvent
consommer davantage d'expansions. Allocations, contrôles, sortie et réclamation
gardent leurs coûts. Tous les plafonds et crédits restent ceux de l'appelant.

Diagnostic initial sur une famille analytique : 32 obstacles, mêmes plafonds,
4 140→10 contrôles de paires mais 6→14 expansions. Il s'agit d'un compromis de
représentation, pas d'un gain CPU contrôlé ou d'une amélioration universelle.
Les 512 graphes finis, y compris graphes vides/clairsemés, sont comparés à un
oracle Floyd indépendant. La régression publique passe sous 64 contrôles là où
le défaut matérialisé conserve son refus historique.

La revue a séparé inspection/certification d'un candidat et orchestration de
réparation (complexités cognitives 12/12, au lieu de28 mélangées). Les politiques
matérialisée et différée occupent leurs fichiers privés distincts, sous contrat
statique de préparation/sortie ; la table immuable possède leur sélection. Graines,
géométrie, quotas et publication restent communs, sans wrapper d'ancien chemin.
Le propriétaire passe de570 à332 lignes après cette séparation et ses includes :
il s'agit d'un déplacement des responsabilités, pas d'une réduction du code global.
L'admission/publication finale est aussi partagée, sans épilogue propre à une politique.
L'inventaire
à seuil zéro est une mesure, pas un passage de lint. Les deux diagnostics stricts
`IndexedAdjacency` hérités sont identiques sur référence/candidat et restent
ouverts. Les nouveaux includes nécessaires et la conversion float→double sont
réparés sans suppression ou seuil nouveau.

Un contrôle rouge du premier prototype reproduit la perte de diagnostic des
expansions sur refus géométrique tardif. Le comptage par phase conserve maintenant
ce travail, aussi pendant les exceptions. Le test de capacité incompatible utilise
un compteur neuf : réutiliser un compteur supérieur au plafond rendait la requête
invalide avant le contrôle de capacité et ne testait pas cette dernière.

État des cinq catégories :

1. Contrat/optimum fini et quotas : 512 graphes /1772 évaluations passent, avec
   l'oracle indépendant et les régressions historiques de guidance. La régression
   publique consomme10 paires/14 expansions ; le refus tardif conserve les crédits.
2. C/Java/ABI et anciennes scènes : 80 CTests par OS puis FFM/publication passent
   avant la dernière séparation. Douze contrats et FFM/publication Linux passent
   après celle-ci ; 13 contrôles Windows, puis huit et FFM/publication passent.
   Six gardes déclaratifs supplémentaires passent avec mutations des inscriptions,
   identités C/Java et mode ajouté sans inscription. Aucune qualification GUI interactive.
3. Mémoire/revue stricte : ASan/UBSan partiels C++ et C passent après réparation
   du lien C, en réutilisant les objets FFI du SDK dans une archive paresseuse et
   les propriétaires instrumentés. Le refus de lien initial reste conservé.
   Le test C étend les allocations réelles aux cinq tailles56/57/58/59/60 :
   les trois queues partielles invalides sont ignorées, sans lecture hors allocation ;
   le champ complet de60 octets n'exige pas le padding de la structure64.
   L'ensemble sanitaire partiel final passe aussi, sans SDK intégralement instrumenté.
   Memcheck sur les deux exécutables du SDK final : 5703 allocations C++ et5906 C,
   toutes libérées, zéro erreur/fuite. Cela ne mesure pas la mémoire d'une scène complète.
4. Anciens corpus/Studio : les24 replays finaux passent, six scènes par politique
   et par OS. Chaque réussite individuelle antérieure est conservée ; audit
   géométrique séparé et absence de nouveau premier échec sont vérifiés. La relation
   d'entrée distingue migration additive scène6→7 et comparaison entre politiques,
   sans réécrire les rapports bruts ni affaiblir le CLI strict. Les verdicts natifs
   failed sont conservés ; aucune arrivée collective nouvelle n'est qualifiée.
5. Performances/profil/visuels : les21 clients candidats sont recompilés contre les
   nouveaux headers, puis reliés aux SDK référence/candidat complets. Les21 binaires
   sont identiques ; clients protégés et SDK de référence restent intacts. Leurs21
   contrats absolus passent pour chaque rôle, après fin des autres travaux lourds.
   Aucune comparaison appariée n'est nécessaire sur des images identiques, aucun
   gain CPU n'est revendiqué. Le [visuel natif inspecté](visibility.png) montre le
   contre-exemple à un corps (8→10 paires), le gain à32 (4140→10) et le coût en
   expansions (6→14). Le [profil interactif](flamegraph.svg), aussi
   [rendu en PNG et inspecté](flamegraph.png), contient2861échantillons49Hz, sans
   perte ni pile inconnue ; faits natifs strictement identiques au rejeu non profilé
   sauf temps muraux. Largeur = temps CPU échantillonné, hauteur = appels imbriqués,
   couleurs = distinction des fonctions, pas gravité. Les parts inclusives se
   recouvrent : makeIntent~31,39%, lecture de position~17,90%, orchestrateur de
   récupération~2,80%. Ce profil ne démontre aucun gain comparé ni optimum global.

Les173 tests d'outillage exécutent171 tests et deux skips de plateforme. Le
premier essai échoue avant les gardes CMake, faute de Ninja dans PATH :11 erreurs
d'environnement conservées. La reprise utilise le Ninja installé de CLion, sans
changer les tests ou leurs limites. Les deux diagnostics IndexedAdjacency hérités
ne constituent pas un passage global de lint ; ARCH-001/LINT-002 restent ouverts.

Rejouer les données géométriques du dossier `quota-final` de l'archive avec :

```sh
python tools/visualization/render_stationary_visibility.py quota-final visibility.png
```

L'archive garde sources gelées, recettes, reçus, refus initiaux et comparatifs.
Les gros rapports hors cas complet retenu sont projetés en observations finales ;
leurs fichiers bruts restent dans le workspace, identifiés par taille/hash, sans
écrasement. Les données brutes perf restent dans le cache Linux, pas dans Git.

La composition sérielle utilise maintenant le **SDK standard**, mode explicitement
choisi et aucune substitution d'objet algorithmique. Trois prévisions conditionnelles
terminent sans relance, à5293/8192 pas et54,3833 s virtuelles sous l'horizon60 s.
Le producteur exige `--one-attempt` et l'unicité des acteurs essayés ; un code retour0
sans complétude conditionnelle ne suffit pas. Les contrôles exacts de tous les corps
restent exécutés ; rayons physiques seulement, aucune annulation du refus CBS avec
sa réserve de suivi0,05. Ni publication/exécution collective ni mémoire globale
ne sont qualifiées ; permissions, révisions et crédits cumulatifs restent à contractualiser.

Fondements consultés : [LazySP, laboratoire des auteurs](https://personalrobotics.cs.washington.edu/publications/dellin2016lazysp/)
et [Lifelong-GLS](https://arxiv.org/abs/2105.12076). L'implémentation reste dans RGN ;
la complétude d'un graphe fini sous hypothèses et budgets suffisants ne prouve
pas celle du générateur géométrique continu ni la progression d'une foule.
