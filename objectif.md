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
les modèles hôtes. Le DSL existe en C++ ; la façade Java ne constitue pas
un second moteur et ne doit pas contenir une copie des algorithmes natifs.

### Action courante — P40b.2b — Clés de réparation commune, profil et requête

#### Contexte et résultat requis

U04/U05/U07/U25 demandent des stratégies incrémentales extensibles configurables
par couche, avec les mêmes contrats natifs et Java. T15 garde IDs stables,
changements immuables, ressources explicites et refus de remesh sans mapping.
Les solveurs LPA*/D* Lite/D* et la résolution C++ sont autoritatifs.

Le [raccord des registres aux contextes C](docs/kernel.md#captured-incremental-registry),
commit 30eaaea34, est la dépendance physique. Ses décisions, alternatives,
sources et 66 validations ciblées sont archivées dans docs/architecture.md,
docs/kernel.md et docs/build.md. Les fixtures de délégation et les drivers
Ground/Volume/mixte existent ; leurs algorithmes ne doivent pas être recopiés.
Le lot courant porte les clés par couche. P40/T172, le grand DSL et le backlog
**17/22** restent ouverts ; Java incrémental vient après ce contrat natif.

#### État constaté et limite de l’API actuelle

- NavigationProfileBuilder::Routing::repair accepte une clé ouverte, des
  ressources et une révision. ProfileComposition prépare une unique sélection
  de réparation ; NavigationProfileBuilder::build en dérive un snapshot au
  moyen du NavigationConfigurationBuilder existant.
- NavigationProfile possède la configuration ordinaire et son snapshot repair.
  NavigationProfile::request applique NavigationRepairOverride via la même
  résolution native. La requête ne garde pas de pointeur vers ses DTO empruntés.
- La dérivation interne actuelle utilise request(strategy + incremental).
  Son origine interne ne doit pas être présentée comme une sélection externe
  commune/profil. Auditer le propriétaire natif avant d'exposer ces rôles :
  les bindings ne doivent pas inventer une seconde hiérarchie de résolution.
- RgnNavigationProfileComposition::repair porte déjà une clé ouverte.
  RgnNavigationProfileOptions::repair et les sections/requêtes incremental
  gardent des enums historiques. RgnNavigationProfileSearchKeys et
  ResolveSectionsWithSearchKey ne concernent que le statique ; ils ne doivent
  pas devenir implicitement des paramètres de réparation.
- Les permissions externes restent distinctes des droits internes nécessaires
  pour dériver le snapshot réparable. Les profils restent des valeurs sans
  registre/callback ; NavigationContext retient les registres sélectionnés et
  refuse leur fermeture prématurée. NavigationSession garde planning/autorité.

#### Décisions et audit préalable au code

1. Définir le choix de réparation par couche d'abord dans le propriétaire natif,
   au moyen de valeurs typées possédées et du résolveur existant. Conserver les
   ressources et révisions explicites, l'héritage par absence et le sens des zéros.
   Distinguer l'origine du choix externe de la dérivation technique du snapshot.
   Si une nouvelle donnée/primitive native est nécessaire, la documenter avec
   alternatives et trois sources pertinentes avant de la porter en C/Java.
2. Garder la séparation recherche statique/réparation. Un changement de l'une
   ne réécrit pas l'autre. Refuser les formes ambiguës et vérifier les permissions
   avant de décoder la nouvelle clé. Le résolveur canonique décide et possède
   le résultat ; aucune priorité reconstituée seulement dans Java ou le transport.
3. Porter le contrat par API/records additifs ABI 11, sans modifier les layouts
   historiques ni deviner un enum inactif. Les anciennes entrées restent intégrées
   et consommables. Aucun registre dans le profil, nouveau budget, retry caché,
   grant renouvelé ou remplacement d'une autorité engagée.

Alternatives à comparer explicitement : ajouter une valeur de politique native
résolue avec les sections, compléter les entrées du builder de profil sur le
même résolveur, ou une nouvelle résolution indépendante. Cette dernière serait
une architecture concurrente et doit être écartée. Ne pas figer un record C
avant d'avoir établi sa signification et ses origines côté C++.

Sources de départ, trois travaux indépendants déjà consultés :
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii)
(contrats/propriété/emprunts),
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(ABI, scopes et upcalls),
[Koenig/Likhachev D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)
(état révisable, capacités et changements orientés).
Elles ne spécifient pas la priorité des configurations RGN : compléter par des
sources primaires adaptées à la résolution des couches avant ce choix. Les
règles de hiérarchie convenues avec l'utilisateur sont des exigences séparées.

#### Prochaine action et critères de fin

1. Auditer configuration.h/configuration_capture.cpp/configuration.cpp et
   profile.h/profile_composition.cpp/profile.cpp ; tracer C sections/profile/request
   et les origines exposées. Consigner le contrat retenu et ses limites ici avant code.
2. Implémenter le choix commun/profil/requête dans le propriétaire natif, puis
   son transport. Qualifier héritage, priorité, révisions, permissions, propriété
   et quotas au même endroit ; pas de copie des calculs de recherche.
3. Fixer le scope dans tools/test/DEVELOPMENT.md : trois à cinq catégories ciblées
   et régressions directes seulement. Les tests doivent vraiment choisir des clés
   distinctes par rôle et atteindre les factories/réparations et commandes/reçus
   Ground/Volume/mixte. Une clé stockée mais non employée n'est pas une preuve.
   Windows/Linux, mêmes arbres, formatter épinglé write/check, naming avec les
   compdb existantes et fichiers non parsés explicitement signalés.
4. Archiver les résultats dans docs/, commit/push segmentés puis remplacer ce
   bloc. Poursuivre génération FFM/façade Java complète et ses parcours physiques,
   avec audit du plafond d'arguments jextract Windows et durée des callbacks.

#### Contraintes et continuité

ABI additive, C++ autoritatif, runtime indépendant du Studio/profilage/hôte.
Distinguer work/grantWork, PMR/scratch, wire et VM/hôte/allocateur ; aucun RSS
plafonné déduit des bytes logiques. Les consommateurs C de réparation possèdent
un candidat explicite par épisode. Ils ne qualifient pas le cas d'un appelant
C++ gardant la même adresse de WorkBudget entre épisodes ; cette limite reste
visible dans docs/ et doit être traitée avec un consommateur réel si nécessaire,
sans ajouter une API artificielle ou un nouveau grant pour rendre le test vert.
Pas de copie SDK, campagne globale ou cache/profil runtime implicite.
L'édition utilisateur docs/edgn/steering.txt reste hors modifications et index.
L'objectif complet et ses cinq obligations globales restent actifs.
