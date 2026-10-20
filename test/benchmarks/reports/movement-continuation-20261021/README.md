# Continuation possédée des mouvements réservés

Qualification ciblée du **21 octobre 2026**, référence `ae7327fe`.
Le [contrat](../../../../docs/movement_continuation.md) est livré en C++/C/Java,
ABI **1.136**. Le propriétaire capture les contrôleurs indépendants, les états
complets, les identités et les contrôles ; chaque frame autorise toutes les
commandes ensemble ou refuse sans préfixe. Les occupations doivent être déjà
publiées. Cette API ne choisit ni ordre, ni départ, ni route.

Les **neuf grands refus Ground restent ouverts**. Le témoin utilise un ordre
explicite privé et une cinématique exacte ; aucune publication dans les acteurs
Studio, nouvelle session GUI ou admission mémoire globale n'est qualifiée.
Les huit grands optimums exacts CBS restent hors critères de clôture, selon le
[périmètre accepté](../../../../docs/cbs_delivery_scope.md).

## Cinq catégories de preuve

| Catégorie | Périmètre vérifié |
| --- | --- |
| Contrats natifs | Douze replays : trois échelles, deux sens et deux courbes ; observations réordonnées, sources libérées, attente et fins natives. Révisions, horloges, occupation fixe remplacée, réentrance, annulation et exceptions ; refus sans commande partielle. Caps nuls/petits et frontière mémoire exacte, charges restituées. |
| Horloge et ports | Contre-exemple natif rouge/vert conservé. Sept intervalles absolus, 104 additions et 24 entrées invalides dans quatre modes d'arrondi. C11 et Java refusent aussi le pas arrondi, sans consommer de frame. ABI/layout/exports, suite Java FFM, Javadoc/Spotless et publication locale. Une exception de copie Java révoque son propriétaire sans invalider une capture indépendante. |
| Exécution collective | SDK complet Windows/Linux, sans substitution d'objet. Les JSON natifs complets, états exécutés compris, concordent. 64 occupations / 1 158 points ; 1 029 frames / 3 087 commandes, dont 1 078 attentes ; trois fins au repos à 54,400003 s globales. 2 074 464 intervalles de paires vérifiés exactement. |
| Propriété et architecture | Réutilisation de `ControllerCapture`, du checkpoint commun, de l'exécuteur réservé et de l'intégrateur. Buffers admis, contrôle conservé entre les frames, couples table/génération et intentions vérifiés. Revue Clang ciblée, sanitaires partiels et Memcheck ; carte de packages Java acyclique. Le prédicat d'addition a son contrat propre dans le framework mathématique. |
| Non-régression et observation | Contrats historiques ciblés, Recast édité dans les deux sens et consommateurs Studio headless ; anciens objets du SDK et clients protégés comparés. Les 21 entrées de benchmark gardent leurs contrats d'origine. Figure issue des états réellement exécutés, profil du témoin isolé conservé. Aucune qualification GUI/CPU/architecture globale. |

Les résultats, sélections exactes, JUnit et sorties brutes sont dans
[`evidence.zip`](evidence.zip), indexés par
[`qualification.json`](qualification.json). Les campagnes larges précèdent
l'isolation du helper arithmétique ; les derniers contrôles natifs et l'identité
des anciens objets couvrent cette isolation. Les validations Java seules ne
requalifient pas les consommateurs natifs inchangés.
Les 21 clients de benchmark ont d'abord été recompilés et exécutés avec leurs
contrats absolus d'origine. Leur liaison finale au SDK courant conserve chaque
binaire exactement ; ces preuves sont héritées par identité, sans nouvelle
mesure comparative ni gain CPU revendiqué.

## Défaut d'horloge corrigé

À une origine de simulation `2^50`, le pas binary32 `.3F` vaut exactement
`5033165 / 16777216`, mais son addition binary64 donnait un intervalle de `1/4`.
Comparer la formule à compteur avec l'addition flottante acceptait ces deux
résultats également arrondis. Une simple soustraction ne suffit pas non plus :
`1 + 2^100` perd l'origine, tandis que la soustraction flottante retrouve `2^100`.
Les deux contre-exemples rationnels et le refus initial sont conservés.

Le framework prouve maintenant l'addition exacte de deux nombres non négatifs :
la soustraction au plus grand opérande est exacte sous les conditions de
[Sterbenz, exposées par Flocq](https://flocq.gitlabpages.inria.fr/theos.html) ;
son égalité au petit opérande établit l'exactitude recherchée. Le code vérifie
le format et les subnormaux graduels, préserve l'arrondi et n'ajoute aucun epsilon.
Cette justification porte sur le prédicat, sans preuve formelle du moteur entier.

## Coûts et limites

Avec M membres, K contrôleurs, I identifiants copiés et F signaux : stockage
retenu O(M + K + I + F), index en O(M log M), lectures par frame en O(M log M)
et checkpoints O(K). Les certificats de table, prédictions, callbacks,
allocations/destructions et transports gardent leurs coûts propres. Les détails
et hypothèses sont commentés dans les implémentations ; aucun gain CPU n'est annoncé.

Le témoin retient **29 984 octets supplémentaires** pour son propriétaire.
La charge reste stable pendant ses frames et revient à sa valeur initiale après
destruction ; cela ne mesure ni le pic transitoire des callbacks ni le RSS.
Les crédits prévisionnels restent **5 293 / 8 192**, sans relance par membre.
Le refus séparé avec la marge demandée **0,05** reste conservé ; les rayons du
témoin exact ne constituent pas un fallback du CBS ou un changement de défaut.

La figure montre les trois mobiles ; les autres occupations ne sont pas dessinées.
L'origine de temps est le début de la continuation, après environ 37,25 s globales.
Points : premiers états ; étoiles : fins natives ; tirets : vitesses maximales.
Les états de fin ne sont pas des flags d'arrivée Studio fabriqués.

![États réellement exécutés](actual-execution.png)

Le profil conserve **427 échantillons**, zéro perte et zéro pile inconnue ;
les périodes représentent 8,714 s CPU échantillonnées. Il inclut préparation,
audit privé exhaustif et sérialisation JSON. Le propriétaire de continuation
apparaît dans 30,91 % du poids inclusif ; l'audit exact de séparation dans
34,66 %. Ces proportions peuvent se recouvrir et ne constituent pas une mesure
du seul exécuteur en production. La capture profilée conserve le même binaire
et les mêmes JSON complets que l'exécution ordinaire. Aucun gain CPU ni baisse
de seuil n'en est déduit. [Flammes interactives](flamegraph.svg).

## Rejouer et poursuivre

```powershell
python tools/test/development.py --scope movement-continuation --build build/Windows/editor --publication
python test/benchmarks/reports/movement-continuation-20261021/verify.py
```

Le vérificateur contrôle les preuves figées. `--current` ajoute l'identité des
sources courantes, en normalisant seulement CRLF/LF. Il ne relance pas les tests.
Les recettes, sources et entrées du témoin sont conservées dans l'archive.

Prochaine action PLAN-001 : publication et consommation dans les acteurs Studio,
choix d'ordre/dépendances explicitement autorisé, fraîcheur des observations,
occupations futures et récupération sûre. Auditer aussi reprise, persistance,
rapports et rendu. Aucun agent déjà garé n'est déplacé implicitement et aucun
refus historique n'est converti en arrivée. `remaining` reste à **108 / 212**,
avec **11 tickets actifs** ; aucune case n'est close par cette unité.
