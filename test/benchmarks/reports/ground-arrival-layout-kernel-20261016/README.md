# Placement terminal : noyau partagé

16 octobre 2026 — ARCH-001 / PLAN-001. Le calcul de grille et la contenance des
sous-régions quittent Engine pour `planning/coordination/arrival`. Le comportement
réservé reste identique dans le périmètre contrôlé. **Le placement réactif n'est
pas encore exposé** : ce lot prépare la correction identifiée par le
[diagnostic terminal](../ground-terminal-diagnosis-20261016/README.md).

## 1. Contrat et architecture

`ArrivalLayoutContext` emprunte les observations, l'indice du participant, celui
de la proposition, le nombre maximal d'options et la marge de son propriétaire.
`ArrivalLayoutStrategy` est un port statique typé, sans état ni allocation. Une
grille unique l'implémente ; l'adaptateur réservé sélectionne ce port et conserve
les capacités Ground/repère fixe ainsi que la conversion des résultats.

Les données et la contenance fermée sont partagées. L'ancien type d'observation
Engine devient un alias du contrat commun ; les anciennes formules sont retirées
des adaptateurs. Le kernel dépend de la fondation géométrique, sans dépendance
vers Engine, CBS, Studio ou FFI. La fabrique de contrôleurs réservés est conservée.
La [carte des services](../../../../docs/frameworks.md) décrit les propriétaires.

Coût : O(n) lectures et O(1) scratch par proposition, aucun stockage retenu.
Les captures restent chez le consommateur, avec ses plafonds/ledgers. Les valeurs
proviennent de la configuration publique existante. Aucune ABI, identité de mode,
valeur de défaut ou quota n'est ajouté ; baseline numérique **164**, ABI **1.126**.
La proposition n'est ni un certificat de terrain, ni une preuve de packing complet
ou de progression. Les contrôles physiques et publications restent chez leurs
propriétaires.

Quatre unités passent le lint strict du dépôt, sans règle désactivée. Complexités
cognitives mesurées : classement géométrique22, proposition6, adaptateur3,
contenance2. Le classement22 conserve son calcul antérieur et sa responsabilité
unique. La fixture candidate40 est revue : vérification d'un groupe10 et boucle
des variantes10. Cette dernière séparation ne change ni l'archive native ni le
reporter Linux, hashes vérifiés. Aucun audit global d'architecture n'est annoncé.

## 2. Formule de référence et port partagé

Pour chaque compilateur GCC13 et Clang22, **1656 propositions sont comparées bit
à bit à la formule d'avant extraction**, position et précision incluses. Le code
de référence provient de `050dbe39`, adapté uniquement pour coexister sous un autre
nom et les types privés courants. Les variantes couvrent trois échelles, trois
verticales, deux translations et 4/8/16/64 participants ; inversions, séparations,
contenance et refus historiques restent vérifiés.

ASan/UBSan couvrent les trois unités de production concernées, la fixture et
l'adaptateur de référence. Le reste de la bibliothèque reste Release : aucune
instrumentation globale n'est revendiquée. Le port direct refuse aussi les indices,
options et marges invalides. Les propositions n'allouent pas de capture retenue.

## 3. Consommateurs et parité

Le scope final Windows passe **15/15 CTest**, puis Gradle `check nativeTest` et
publication locale : 27,99 s de CTest et 25,32 s pour Java. Il conserve les gardes
de configuration, packages, ABI et les **556 exports C**. Les 48 configurations
de capsules partagées C++/C/Java sont rejouées sous Windows ; les mêmes 48 cas
publics Engine passent sous Linux. Ce sont des tests bornés à quatre sur sol plat.

Les replays Studio réservés couvrent **19 scènes avant et 19 après** : un contrôle
de précision à un participant, puis trois topologies, deux poses et trois ordres
à quatre. Les scènes demandées sont identiques ; toutes les données des rapports
hors temps CPU sont identiques, y compris trajectoires, arrivées, choix CBS,
recherche et mémoire. Les 38 audits balayés passent. Le comparateur exclut les
mesures `*_ms` et `ground_stages_ns`, en conservant intégralement la configuration
`scene`. L'oubli initial des quatre timers Ground en nanosecondes est conservé
comme diagnostic du comparateur ; les exécutions natives ne sont pas répétées.

## 4. Anciens benchmarks et refus conservés

Les **21 anciens contrats absolus** passent, avec les mêmes harnesses, données et
plafonds du framework de régression. Le premier comparatif qualifie **20/21** et
classe `volume-query` **inconclusif** : candidat50,821 ms, référence50,742 ms,
mais contrôle55,940 ms au-delà de55,817 ms permis. Son rapport reste en échec.

Les deux exécutables `volume-query` sont identiques octet pour octet. Un unique
rejeu isolé avec la même politique qualifie ce contrôle : référence48,661 ms,
candidat47,928 ms et contrôle48,758 ms. Aucun seuil n'est modifié. Les 21 entrées
sont donc individuellement qualifiées ; cela ne transforme pas la première
campagne en21/21. Aucun gain CPU n'est attribué à cette extraction.

La recomposition Linux réutilise les objets Release de référence inchangés et
recompile les huit unités natives propriétaires ainsi que le consommateur Studio.
Les sources/harnesses protégés, commandes, identités et rapports sont conservés.
Ce lot ne constitue pas un nouveau build Linux complet, un replay global Recast
ou une qualification de tous les modes et domaines.

## 5. Profil CPU et suite

Un profil Release des 48 cas CSV Engine plus les contrôles historiques conserve
exactement la sortie sans instrumentation : **0 chunk perdu, 0 symbole inconnu**,
499 Hz, piles DWARF64K, ring1024 pages. Périodes CPU cumulées3,986 s ; parts inclusives
observées : grille≈0,05 %, support≈5,48 %, CBS≈23,63 %. Ces parts peuvent se recouvrir
et ne représentent pas un comparatif de vitesse ou toute l'application.

![Profil du corpus public Engine](flamegraph.png)

La largeur encode les périodes CPU échantillonnées, en millisecondes ; la hauteur
représente la profondeur des appels et les couleurs identifient les fonctions.
[SVG interactif](flamegraph.svg) · [mesures et hash de l'enregistrement](profile.json).
Le `perf.data` brut reste sous `build/ground-arrival-layout-kernel-20261016/profile`,
hors Git ; les piles textuelles sont dans l'archive.

Prochaine action : exposer explicitement ce calcul au placement réactif en gardant
les régions publiques, la recherche fine, les capacités et la certification native,
avec C++/C/Java/Studio. Aucun des 24 refus à seize de la matrice réactive n'est
déclaré corrigé par ce refactor. PLAN-001/ARCH-001 restent partiels.

[Résumé borné](validation.json) · [identités des sources](source-identity.json) ·
[sorties et recettes](evidence.zip) · [manifeste](archive-manifest.json).
