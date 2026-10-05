# CBS : enveloppe de départ à routes fixes

PLAN-001 / ARCH-001, **5 octobre 2026**, référence `00a6006e`.
La composition à routes fixes transporte maintenant les options effectivement
admises, la fenêtre et le rayon certifié sous `CbsFixedPairEnvelopeStrategy`.
L'admission unaire et le premier contact sont partagés avec la façade scalaire
historique ; le kernel radial reste unique. Le moteur CBS conserve sa composition
scalaire et ses caches : l'agrégation sur toutes les routes et la correction du
matching canonique constituent la prochaine unité, encore ouverte.

## Cinq catégories validées

1. **Contrat fini indépendant** : **52 992 cas**, **48 000 départs faisables**.
   Fenêtres 0/2/5, tous minima dans la fenêtre, options absentes ou avec trous,
   exclusions asymétriques 0/2, contacts contigus/supplémentaires/exclusion totale,
   routes 0/63, deux placements et ordres d'acteurs, exposants 0/500/1000,
   plafonds 0/base/base+quantum/infini. Chaque descendant faisable domine au
   moins un corner. Le minimum des objectifs canoniques complets à 24 termes,
   repliés dans l'ordre natif, reste inférieur ou égal à chaque objectif faisable.
   Les corners ne sont pas présentés comme des solutions réalisables.
   Clang 22.1.8 Linux x86_64 et GCC 13.1.0 Windows x86_64, O2 strict sans
   fast-math, reproduisent exactement les mêmes comptes.
2. **Substitution, budgets et compatibilité** : **387 096 préfixes** budget/cancel
   comparés à la référence scalaire immuable de `00a6006e` et au kernel radial
   antérieur conservé dans les tests. Coûts bit à bit, complétude, ordre des rappels,
   travail et refus exacts. **17 640 résultats partiels**, **13 608 enveloppes
   unaires**, **7 146 rayons positifs**, dont **4 032 partiels**. Quatre substitutions
   séparent scalar partiel, inconnu sans composante, rayon partiel et noPath exact ;
   les inconnus sans rayon gardent le plancher unaire. Une admission interrompue
   ne publie aucun certificat. Les 64 anciens cas de composition/cache passent.
   Le helper de corners vérifie les soustractions avant addition jusqu'à SIZE_MAX ;
   ce test pur ne rend pas le domaine natif éligible à une fenêtre SIZE_MAX.
3. **Consommateurs et parité** : cinq anciens exécutables recompilés contre les
   headers candidats **5/5** ; scopes réutilisés `cbs-bounds` **11/11**,
   `cbs-scale` **18/18**, `coordination` **35/35**. Corpus Recast externe Dungeon
   et Undulating, mondes édités et deux directions conservés ; Java Gradle
   `nativeTest`, Spotless, Javadoc et publication locale passent. Aucune identité
   publique C++/C/Java, mode ou implémentation Java ajouté ; la fixture GCC couvre
   ce contrat privé, elle n'est pas une qualification globale Windows.
4. **Studio et régression contrôlée** : quatre originaux 12/24 aller/retour
   conservent exactement tous les champs hors temps : objectifs, routes, statuts,
   admissions, contrôles, états et scratch. Les deux 12 arrivent ; les deux 24
   restent refusés au million de contrôles, zéro arrivée. La bibliothèque avant
   extraction est restaurée en remplaçant le seul objet CBS ; son SHA est
   exactement celui de la bibliothèque initiale retenue. Les 20 benchmarks sont
   relinkés contre ces mêmes objets : 19 binaires sont identiques, seul
   `navigation-engine` diffère. Son contrat absolu et huit tours alternés
   référence/candidat/contrôle passent les gardes existants 10 % / 5 ms :
   médianes 35,200 / 35,041 / 35,478 ms. Les huit catalogues physiques
   2/16/64/128 aller/retour gardent 41 métriques exactes et passent aussi le
   comparatif contrôlé : médianes natives 530,070 / 496,153 / 514,628 ms.
   Dispersion et contrôles figurent dans les reçus ; aucun gain de vitesse revendiqué.
   L'échec absolu streaming et ses contrôles inconclusifs restent conservés,
   sans nouvelle campagne globale ni affirmation 21/21.
5. **Architecture et conventions** : admission sous contrat statique, composition
   scalaire et composition enrichie distinctes, kernel radial commun ; dépendances
   possédées par valeur, ports empruntés synchrones, aucun callback/géométrie/snapshot
   retenu ni allocation supplémentaire. Lint strict **deux unités passantes**,
   consommateur natif O3 avec port bool et fixture O2 avec port optional.
   Complexités cognitives : admission **3**, façade scalaire **1**, enveloppe **4**,
   corners **2** ; préparation native **11 inchangée**, fixture maximale **18**.
   IDE VCS, imports Java, identité RGN et diff propre passent. Slots PMR **64 octets**
   et ordre des contrôles inchangés. Ces mesures bornées ne certifient pas SRP
   globale ni ARCH-001.

## Limites et prochaine action

Les **six dépassements flottants** du matching sont reconfirmés sur les headers
actuels, via 6 720 sorties du contrat fini déjà retenu. Ils ne sont pas corrigés
par ce transport. Le rayon ne représente ni un gain scalaire additif ni une
solution réalisable. Une enveloppe appartient aux mêmes routes immuables,
fenêtre et options unaires admises ; les préconditions du domaine relatif,
de l'horloge et des holds restent nécessaires.

Agréger les enveloppes de toutes les paires de routes admissibles sans utiliser
les coupures scalaires pour omettre une couverture nécessaire ; qualifier ensuite
la borne dans l'objectif complet du nœud. Rejouer les six contre-exemples et les
gardes Studio avant variantes/CPU. Ne pas sommer des bornes globales, recopier
la géométrie, muter une clé admise ou ajouter une tolérance de coupe. Les deux
réparations numériques antérieures rejetées sur ressources restent exclues de main.
Les huit refus Studio24, Ground/modèles mixtes, mémoire, GPU et horloges des autres
plateformes restent ouverts ; aucune preuve de progression universelle.

Le premier essai de compilation avait demandé `has_value()` à un port bool :
refus conservé, conversion d'existence commune corrigée. Le lancement GCC sans
répertoire de DLL dans PATH et le premier rejeu auxiliaire numérique contenant des
fonctions inutilisées sont conservés ; aucun warning ni seuil désactivé pour passer.
Les producteurs archivés contiennent des assertions d'état avant mutation et
des chemins propres à ce laboratoire : restaurer ces entrées avant reproduction,
ne pas les rejouer sur un état avancé comme une commande idempotente.

![Travail et mémoire exactement conservés](resources.png)
Image native inspectée : gris référence acceptée, vert admission partagée ;
axes communs par unité, aucun gain d'arrivée ou de vitesse annoncé.
[Mesures](measurements.json), [résumé](summary.json), [gardes](guards.json),
[manifest](manifest.json), [sources, commandes, scènes et reçus](evidence.zip).
Archive : 976,149 octets, SHA-256 `140d304047fa28784b8dc0f20815c698466ac4a5bc81c52e7f9f54e3c7263140`.
