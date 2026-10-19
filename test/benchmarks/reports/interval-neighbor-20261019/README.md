# Intervalles partagés : préparations Ground plus rapides, résultats conservés

Qualification du 19 octobre 2026, référence `a6cd8106`. L'encadrement binaire64
réutilise le contrat adjacent partagé `NormalFloatNeighbor` pour ses bornes.
**Quatre préparations Ground gagnent 36,1 à 38,1 %**, sans changement de sorties,
travail logique ou plafonds. Aucun réglage, mode public, tolérance ou allocation
retenue ajouté. Les neuf refus locaux Ground restent ouverts.

![Mesures contrôlées et instructions](measurements.png)

Gris : référence ; vert : optimisation. À gauche, médianes et min/max de huit
échantillons de huit requêtes natives chacun, hors instrumentation. À droite,
instructions d'une requête avec son client d'observation sous Callgrind.
Ces mesures ont des périmètres et des unités distincts.

## Changement et contrat

Le filtre de séparation temporelle utilise des intervalles à bornes arrondies
vers l'extérieur, puis le prédicat dyadique exact en cas d'incertitude.
`Interval::enclose` appelait deux fois la bibliothèque pour les valeurs normales.
Le helper partagé effectue déjà le pas adjacent par représentation binaire sur
les normaux intérieurs compatibles, avec fallback bibliothèque aux frontières,
pour les autres représentations et sous fast-math.

Pour les entrées non NaN, la symétrie
`next(x, -inf) = -next(-x, +inf)` permet de réutiliser ce contrat dans les deux
directions. Le refus des NaN, les bornes, les flags/errno et le mode d'arrondi
sont conservés. Le fallback exact, les réserves géométriques et les décisions
de collision restent inchangés. Aucun nouveau helper parallèle ou mode d'API.

Une fermeture reste O(1) en temps et stockage local ; N fermetures restent
O(N). Le commentaire propriétaire distingue cette réduction de constante des
coûts du fallback, de l'arithmétique environnante et des allocations/retraits
chez les consommateurs. Le graphe de visibilité conserve son coût asymptotique.

## Mesures contrôlées Linux GCC 13 Release

| Entrée de requête stationnaire | Référence, 8 préparations | Optimisé | Médiane |
| --- | ---: | ---: | ---: |
| Aller, agent 4 | 138,581 ms | 85,732 ms | −38,14 % |
| Retour, agent 4 | 268,238 ms | 166,470 ms | −37,94 % |
| Mélange, agent 3 | 203,555 ms | 130,103 ms | −36,09 % |
| Capture diagnostique, agent 56 | 290,146 ms | 183,883 ms | −36,62 % |

Chaque charge utilise le même client compilé, des scènes/captures conservées et
les configurations effectives de guidance. Le quatrième instantané vient du
[candidat retiré](../ground-owned-recovery-20261019/README.md) : son usage comme
entrée de mesure ne réhabilite aucune récupération ni relance en production.
La mesure native inclut la construction/recherche et la préparation de sortie ;
elle exclut le fitting, la simulation et le retrait ultérieur du résultat.
La durée du processus complet est mesurée séparément, avec les mêmes gardes.

Les quatre contrôles référence/référence, les quatre comparatifs du temps natif
et les quatre comparatifs du processus passent la politique existante : huit
rounds, un warmup, 10 % de régression maximale et 5 ms de jitter. Les sorties
natives de chaque invocation sont conservées. Leur empreinte fonctionnelle
SHA-256 est encodée en entier décimal pour le transport du garde numérique ;
la comparaison conserve le texte entier, sans réduction à la précision float.

Les deux benchmarks protégés modifiés passent les contrats absolus et les
comparatifs contrôlés : `navigation-engine` 37,577 → 37,621 ms et `avoidance`
73,904 → 75,210 ms de médiane du processus. **Aucun gain CPU global n'est
revendiqué.** Les 19 autres exécutables sont identiques à leurs références et
conservent leurs preuves datées ; ils ne sont pas annoncés comme remesurés.
Drivers, objets, baselines et référence ELF sont vérifiés par empreinte.

## Cinq catégories vérifiées

1. **Équivalence numérique.** 1 054 976 cas par rôle référence/candidat sur GCC
   13.3 Linux, Clang 22.1.8 Linux et GCC 13.1 Windows. Bits des deux bornes,
   flags flottants, errno et mode d'arrondi comparés à la bibliothèque hôte :
   quatre arrondis, modes FTZ/DAZ, ±0, frontières normales/subnormales,
   extrêmes, infinis et NaN. Le test reste dans le kernel framework isolé.
   Deux contrats de référence puis deux finaux passent par plateforme.
2. **Consommateurs et transports.** 89 contrats ciblés Windows et 89 Linux :
   séparation, contrôleurs, évitement physique, CBS, C11, ABI, incrémental et
   corpus Recast avant/après édition et dans les deux sens. Java FFM/check et
   publication locale passent sur les deux plateformes. Desktop Windows compilé ;
   Linux headless exécute les mêmes 89 contrats, sans qualification GUI.
3. **Histoire et grands flux.** Par plateforme : 108 rapports/768 arrivées,
   27 rapports Ground/96 arrivées, huit catalogues bornés/192 arrivées et six
   grands flux étendus. **149 comparaisons par plateforme**, faits natifs et
   métriques mémoire identiques après retrait exclusif des durées mesurées.
   Tous les audits physiques applicables passent ; alertes, refus et états
   individuels restent conservés. Les six grands flux gardent leurs verdicts
   natifs, dont les échecs ; aucune nouvelle arrivée n'est revendiquée.
4. **Architecture et revue ciblée.** Un objet natif sur 407 change par plateforme,
   celui de séparation temporelle. Les 406 autres sont identiques. Le helper et
   son consommateur restent dans `framework/math`, sans navigation concrète,
   état global, transport recopié ou configuration ajoutée. Compilation Clang
   stricte et quatre revues Clang-tidy ciblées passent ; diagnostics hors filtre
   conservés, aucune propreté globale annoncée. La signature d'un helper de
   test a été corrigée après diagnostic de paramètres échangeables.
5. **Performances et profils distincts.** Deux benchmarks modifiés requalifiés,
   19 identiques ; quatre mesures de requêtes contrôlées. Callgrind mesure
   161 320 262 → 110 906 572 instructions (−31,25 %) sur un client inchangé.
   Le profil de référence attribuait 38,55 % de ses instructions à `nextafter`.
   Le [flamegraph du flux aller à 64](flamegraph.svg), CPU-clock 49 Hz et piles
   DWARF 32 Kio, ne perd aucun événement et ne contient aucune pile inconnue ;
   ses faits natifs sont identiques à la référence. Il sert à l'attribution,
   sans être une mesure temporelle non instrumentée. Figure PNG inspectée.

La modification finale des commentaires et de la signature du helper de test
est suivie des deux contrats framework finaux. Les objets framework recompilés
restent identiques à ceux des archives candidates utilisées par les replays et
mesures ; ces campagnes ne sont pas répétées sans changement du code exécuté.
ABI, schéma et baseline numérique restent inchangés. Pas de qualification
globale du dépôt, d'autres architectures, de RSS ou de physique hôte externe.

## Refus et limites conservés

Le premier oracle inline donnait un faux écart de flag sur la référence
elle-même : le compilateur réutilisait le test d'un NaN signalant entre deux
observations. Les appels opaques empêchent cette optimisation du harnais ;
la comparaison des flags n'est pas supprimée. Versions et échec conservés.
Le premier choix de targets Linux réclamait le desktop absent du build headless ;
la politique Linux ne retire que ce target, les tests restent identiques et le
desktop est compilé sous Windows. La première adaptation des métriques émettait
un digest hexadécimal refusé par le parseur numérique ; sa représentation
décimale exacte conserve tous les bits. Ces erreurs d'outillage restent archivées.
Le warmup du premier adaptateur est identifié par sa copie conservée dans le
dossier refusé et exclu des 104 invocations qualifiées ; aucun résultat natif
n'est supprimé.

Le profil à piles 16 Kio conserve 3,083 % de piles tronquées : il reste partiel.
La capture 32 Kio corrige ce défaut d'observation sans modification du programme.
Le prototype de bornes projetées du diagnostic précédent reste exclu : moins de
tests précis mais davantage d'instructions et un temps isolé supérieur.

Ce gain ne change ni la couverture finie des propositions géométriques, ni la
progression collective. Reprendre la réparation des routes face aux nouvelles
occupations fixes : établir faisabilité/dépendances, ownership, invalidation et
publication sous les permissions et quotas cumulés. Préserver l'unique tentative
de guidance par propriétaire, sans relance aveugle ni ledger renouvelé.
PLAN-001/ARCH-001 et les neuf refus Ground restent ouverts/partiels.

## Preuves et rejeu

`evidence-native-windows.tar.gz` et `evidence-native-linux.tar.gz` conservent les
298 rapports comparés, scènes, logs et
audits. Les empreintes des faits de référence sont dérivées des captures
antérieures, dont le chemin et le SHA-256 brut sont retenus. Le vérificateur
recalcule les empreintes hors durées depuis les sorties natives archivées.
`evidence-validation.tar.gz` conserve sources, commandes, receipts, sorties
de mesures, profils et erreurs initiales. Les bibliothèques de référence restent
des entrées locales figées, identifiées par objet ; elles ne sont pas distribuées
dans ces archives. La copie initiale du lien symbolique partagé Linux n'était
pas une référence utilisable et a été retirée ; elle n'a servi à aucun comparatif.

```powershell
python test/benchmarks/reports/interval-neighbor-20261019/verify.py
```

Sur les builds configurés du dépôt, `tools/test/development.py --scope
framework-core` rejoue le contrat permanent. Les sélections élargies et leurs
commandes exactes sont conservées dans les politiques/receipts ; les scripts
privés de lien réutilisent les objets figés identifiés, sans prétendre être un
installeur autonome. Pour reconstruire référence et candidat depuis Git, utiliser
le [garde de régression documenté](../../../../tools/test/NATIVE_REGRESSION.md)
avec `a6cd8106` comme référence et les mêmes options Release.
