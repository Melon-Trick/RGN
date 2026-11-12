# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif demeure actif jusqu'à sa réalisation complète ; terminer une unité
ne ferme aucune obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P43e — Ressources partagées dans les compositions mixtes

#### Contexte et résultat requis

U09/U19/U25 imposent partage léger explicite, précision et bindings fidèles.
Les [ressources C](docs/build.md#geometry-resource-transport) et leurs
[façades Java/contextes simples](docs/build.md#java-geometry-resources) sont
qualifiés ; décisions dans docs/architecture.md, contrats dans docs/kernel.md.
ABI actuelle **13**. Le [backlog global](remaining.md) reste **17/22**.
La [parité géométrie/source](docs/kernel.md#geometry-source-parity) reste ouverte :
partage mixte, import de topologie/Volume alternatif, autres opérations unitaires.
Aucune de ces obligations ne disparaît à la clôture d'une tranche.

Résultat courant : NavigationSourceComposition doit capturer des GroundMesh et
Volume existants, avec sampler/provider par corps, variantes/source et placements
propres, ports/transferts et profils existants. Même ressource dans plusieurs
contextes simples ET mixtes, fermeture du handle avant consommation, sans rebuild
ou classifier, sans nouveau compositor/executor. Conserver les entrées depuis
triangles/classifier et leurs consommateurs réels.

#### Audit et décisions à documenter avant code

1. Lire source_composition.cpp entier, SourceCompositionWire, contrats C/Java,
   NavigationGroundDomain/NavigationVolumeDomain et capture existante. Ces deux
   types C++ possèdent déjà shared_ptr<const GroundMesh/Volume>. Le transport
   reconstruit encore la géométrie. Identifier précisément le raccord commun,
   pas dupliquer BodySamplers, conversion des ports/transferts ou génération.
2. Choisir des entrées typées distinguant construction et ressource résidente,
   indépendamment de source/policy/placement. Pas de nullable bag avec champs
   silencieusement ignorés, de géométrie factice ou de reconstruction cachée.
   Examiner extension additive, DTO/version explicite ou export séparé ; inventorier
   layouts/consommateurs/ABI avant décision. Arguments FFM actuels 62169 octets
   par OS sous cap 65536 : préserver les APIs et le cap, mesurer si modifiés.
3. Réutiliser les owners/borrows/capture et codecs existants, avec fence avant
   callbacks/sorties. Les callbacks Ground sont retenus par contexte ; les
   classifiers de build ne le sont pas. Une fermeture de façade n'invalide pas
   les shared_ptr capturés, sans retenir une arena fermée. Rendre visibles les
   bytes partagés une fois et ceux propres à chaque source/capture/query.
4. Préserver repères/révisions/ports qualifiés, commandes/reçus et validation
   physique hôte par corps. Le mesh érodé n'est pas un certificat universel ;
   MovementBody.value ne révèle aucune dimension. Pas de merge par position,
   mapping de remesh implicite, retry de budget ou seconde autorité.
5. Reconsulter trois sources primaires indépendantes pertinentes avant de fixer
   signatures/erreurs/lifetimes ; expliquer alternatives et limites ici puis
   implémenter sans nouvelle validation d'architecture. Points de départ :
   [Core Guidelines F.27](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rf-shared_ptr),
   [Oracle Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html),
   [Recast rcPolyMesh](https://recastnav.com/structrcPolyMesh.html).
   Leurs garanties générales ne remplacent pas les contrats natifs locaux.

#### Validation, stockage et suite

Fixer avant exécution le scope exact dans tools/test/DEVELOPMENT.md. Trois à cinq
catégories significatives : assemblage/repères, partage/lifetimes, consommation
physique statique et réparée, quotas/refus, révisions/substitution. Les tests
consomment le même objet natif après fermeture de handle et distinguent les
propriétaires de callbacks ; pas seulement un DTO/layout. Régresser uniquement
les contextes/codecs modifiés. Probes ABI/FFM si modifiées, formatter/nommage C++
ciblé avec non parsés explicites et Java formaté/idempotent/imports propres.

Arbres, objets, bibliothèques et outils existants ; cibles explicites, pas de
campagne Kernel/Studio/Paper, nouvelle copie de SDK ou archive brute. Nettoyer
les sorties inactives. Préserver steering.txt, foxglove, sources, références,
licences et FlameGraph. Les catégories Java seules ne relinkent pas tous les tests.

Prochaine action : auditer le flux de capture mixte et ses consommateurs, fixer
le contrat sourcé ici puis implémenter et qualifier le partage réel. Archiver
résultat/contexte/décisions dans docs/, commit/push, remplacer tout ce bloc par
l'import des géométries hôtes. Les imports doivent ensuite avoir une vraie
propriété/copie bornée ou lease de callback ; aucun stub pour prétendre à la parité.
