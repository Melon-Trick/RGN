# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète ; terminer une
unité ne ferme ni cet objectif ni une obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Contexte et résultat visé

U19/U25 imposent les grands chaînages définis d'abord en C++, puis exposés par
les vrais bindings Java : corps/mouvements, routing/réparation, smoothing,
steering/gardes/axes, évitement/reprise, limites et agent/monde/but. U03/U20
laissent les mouvements et requêtes physiques chez l'hôte. U04/U07 gardent
les couches communes/par profil et les quotas publics. Le backlog **17/22**
et le produit complet restent la cible.

Consommer les propriétaires existants : [profil fluide natif](docs/kernel.md#native-profile-following-chain),
[capture et requête](docs/kernel.md#native-navigation-context) et
[composition générale C/Java](docs/kernel.md#captured-source-composition-binding).
Le transport ABI 11 expose les sources Ground/Volume, ports/transferts, profils
et corps. Le même catalogue natif compose les mouvements déclaratifs et
les modèles hôtes.

### Action courante — P38b — façade Java du registre de steering et phases locales

#### Contexte et résultat visé

U25 demande la parité des capacités de calcul et d'extension. Le
[registre de steering possédé côté C](docs/build.md#c-steering-registry)
repose sur le `SteeringRegistry` natif. Il sert aux contributions,
compositions, recettes/programmes et au suivi admis. Le
[contrat de propriété et de ressources](docs/architecture.md#c-steering-registry)
est fixé et ses limites sont documentées. ABI 11 reste explicite.

Exposer maintenant cet owner dans la famille Java de steering et
raccorder les phases locales. Le noyau C++ porte les calculs,
validations d'axes, régulations et preuves physiques. Les autres
registres et le catalogue autonome restent au backlog global 17/22.

#### Prochaine action concrète

1. Ajouter les symboles, types et constantes du registre à la sélection
   jextract de `modules/rgn-java-bindings/build.gradle.kts`. Régénérer
   hors ligne avec les distributions locales Windows/Linux. Qualifier
   les nouveaux records et callbacks à travers les appels réels.
2. Définir la façade `SteeringRegistry` et les contrats de calcul/
   validation dans la famille appropriée. Transmettre tous les paramètres
   du callback C++ avec leurs options et variantes. Réutiliser les types
   existants et les mécanismes de transport, confinement et erreurs.
   Les crédits et le scratch passent par la portée native temporaire.
   Documenter choix, alternatives et limites avant toute nouvelle API.
3. Injecter le registre dans les terminaux de recette et de composition,
   puis dans la demande d'admission de suivi. Garder l'injection explicite
   du C++. Une recette est un owner de données. Elle ne possède pas son
   registre de calcul. Retenir les stubs Java jusqu'au dernier consommateur
   natif et conserver la règle de fermeture du modèle hôte existant.
   Une admission refusée ne retire pas le registre du suivi engagé.
4. Relire les helpers communs de `steering_phase.cpp`. Raccorder le
   registre aux préparations et continuations locales, y compris les
   recettes et programmes choisis dans le profil. Ajouter des entrées C
   compatibles qui réutilisent ces helpers. Les signatures existantes
   gardent les modes intégrés. Aucun choix par état ambiant.
5. Qualifier trois à cinq catégories ciblées Windows/Linux. Exercer le
   calcul et la validation personnalisés depuis Java, dont le poids nul,
   les variantes/axes, les crédits et scratch refusés même si ignorés,
   les exceptions, la réentrance, les tokens expirés et le confinement.
   Exercer le suivi et les phases jusqu'aux commandes et reçus, avec
   fermeture refusée tant qu'un consommateur natif retient le registre.
   Archiver les preuves dans docs/, commiter et pousser les unités cohérentes.

#### Contraintes et références

Préserver le schéma de rétention existant et les surcharges compatibles.
Vérifier le point de publication natif avant de remplacer une dépendance
Java. La fermeture d'un stub encore retenu doit être impossible. Les
allocations VM et la configuration de l'hôte gardent leur périmètre
explicite. Aucun calcul natif intégré n'est réimplémenté dans Java.

Ces références motivent le contrat déjà retenu. Compléter les sources
si une nouvelle décision sort de ce contrat. Les décisions d'architecture
sont déléguées et ne demandent aucune nouvelle approbation par étape.
[C++ Core Guidelines, interfaces et RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii),
[Java 25 Linker, ABI et durée de vie des upcalls](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Google AIP-180, compatibilités de contrat](https://google.aip.dev/180).
