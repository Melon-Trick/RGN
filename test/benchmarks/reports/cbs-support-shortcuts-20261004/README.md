# CBS : certificats déjà lus sur raccourcis agrégés

Diagnostic isolé du **4 octobre 2026**, PLAN-001 / ARCH-001, production
**71c75935792612ade22a3baf2297dcfc67b031e9**. Le premier scalaire conservé dans un slot agrégé est
retourné par la lecture payée, mais le raccourci de minimum n’appelle pas les
oracles qui alimentent le collecteur de support. Certains certificats complets
noPath restent donc inutilisés, même lorsqu’ils justifieraient un retrait.

## Trois catégories

1. **Observateur indépendant** : 36 cas, 72 ledgers de prévisualisation,
   ordre des participants, bits hauts, noPath complet/partiel, coût fini/inconnu,
   départ positif/maximal, minimum agrégé sans chemin ou partiel fini,
   domaines singleton/multiples et reset. Entrées et crédits inchangés.
2. **Studio courant exact** : dix replays, quatre originaux et six variantes
   ordre/transformation/corps. Tous les compteurs, identités, routes, coûts,
   arrivées/refus et mesures de sécurité non temporelles du catalogue sont
   exactement ceux du lot [supports de routes](../cbs-route-support-20261004/README.md).
   Les deux 12 arrivent ; les huit 24 restent refusés au million.
3. **Intégrité et portée** : sources synchronisées/SHA, bibliothèque et Studio
   vivants inchangés. Seul un objet natif instrumenté remplace son homologue
   dans une copie isolée. Aucune lecture de stockage, géométrie, charge ou
   mutation de production ajoutée ; rapports sous Linux `/tmp` puis archivés.
   Ce diagnostic ne qualifie ni vitesse ni mémoire globale.

| Scène | Raccourcis finis à départ nul | Scalaires complets noPath non transmis | Appels avec retrait prouvé |
| --- | --- | --- | --- |
| catalog-12-volume-False | 1901 | 0 | 0 |
| catalog-12-volume-True | 247 | 0 | 0 |
| catalog-24-volume-False | 5717 | 39 | 12 |
| catalog-24-volume-True | 2800 | 48 | 12 |
| catalog-24-volume-False-mixed | 6578 | 0 | 0 |
| catalog-24-volume-False-order | 5689 | 40 | 13 |
| catalog-24-volume-False-transform | 5655 | 34 | 8 |
| catalog-24-volume-True-mixed | 4631 | 0 | 0 |
| catalog-24-volume-True-order | 2981 | 41 | 8 |
| catalog-24-volume-True-transform | 3305 | 41 | 9 |

![Certificats déjà lus et suppressions justifiées](shortcuts.png)

Bleu : certificats complets noPath ; vert : appels où le domaine de l’autre
participant est singleton et où ce certificat suffit à exclure une route.
Compteurs par appel de prévisualisation : une preuve répétée n’est pas une
route unique ni une économie prédite. Le minimum agrégé entièrement noPath
refuse déjà le nœud ; ce cas n’est pas une nouvelle occasion de retrait.
Les départs positifs, preuves partielles et inconnues restent exclus.

Prochaine action : essayer un observateur synchrone sous contrat qui transmet
le scalaire de la lecture existante, séparé de l’oracle de calcul. Ne pas
ajouter de sondage/cache/crédit caché ; vérifier les optima finis, quotas froids,
anciens consommateurs et dix scènes avant intégration. Aucun candidat livré
par ce diagnostic ; PLAN-001 et ARCH-001 restent ouverts.

## Rejeu et preuves

Linux x86_64, Clang 22.1.8 Release/libstdc++13, CMake 3.28.3/Ninja 1.11.1,
JDK 25 ; CPU, Vulkan/LAB/profiling désactivés. Checkout WSL de validation
`c738208ce6e18a2b83eb3d1b52e892d73479ad5f`, sources propriétaires synchronisées depuis main.
Host physics `not_simulated`, aucune impossibilité certifiée des huit refus.
Extraire [evidence.zip](evidence.zip), adapter les chemins des producteurs
dans `producers/`, construire l’observateur isolé, lancer son contrat puis
les replays ; la référence de chaque scène est archivée dans le lot supports.
Les commandes, helpers, sources originales/instrumentées, scènes, rapports,
sorties et politiques sont conservés ; pas de binaries/objets/bibliothèques.
**74 entrées**, **1129723 octets**, SHA-256
`bc6464b6c19fa2d12099d23030ff27be69622aaae95b116dde60e6fb918a8a77`. [Manifest](manifest.json), [mesures](summary.json),
[gardes](guards.json). Aucun rejeu global ancien présenté comme actuel.
