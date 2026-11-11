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

### Action courante — P40c — Bindings Java incrémentaux complets

#### Contexte et résultat requis

U05/U07/U19/U25 demandent le même contrôle dans les chaînes C++ et Java, avec
calcul natif, stratégies enregistrables et budgets publics. La [capture Java du
registre incrémental](docs/build.md#captured-java-incremental-registry), commit
92ec5cb8f, atteint maintenant préparation, commandes/reçus/arrivée et réparations
sous autorité engagée. Son contexte, ses limites et 46 validations ciblées sont
archivés dans docs/. Le choix de profil par clé est déjà utilisable ; les couches
common/request et la provenance externe Java restent à raccorder. P40/T172,
le grand DSL et le backlog **17/22** restent ouverts ; le C++ reste l'autorité.

#### Sous-lot courant P40c.5 — réparation par couche et provenance Java

U04/U05/U07/U19/U25 imposent commun/profil/requête, paramètres publics et parité
des bindings. Les trois entrées C sont déjà présentes et générées :
rgnNavigationProfileAssembleWithRepairLayers,
rgnNavigationProfileResolveSectionsWithStrategies et
rgnNavigationProfileInspectRepairChoice. Leur [contrat qualifié](docs/kernel.md#repair-layer-transport)
fixe priorité, droits, révisions et limites. La façade Java doit les consommer,
pas recalculer leur politique. Ce lot vise à terminer ce raccord P40c, sans
annoncer la fin automatique de T172 ou des obligations globales.

#### Propriétaires constatés et décisions avant code

1. NativeProfileBuilder possède le RepairSettings historique (enum), et
   ProfileRouting.repair(String, ressources, revision) sélectionne déjà une clé
   de profil via le même owner de composition. NavigationAlgorithmKey possède
   les conversions enum/clés ; le réutiliser sans nouveau catalogue dupliqué.
   Exposer une sélection typée common/profile avec clé, ressources et révision,
   et un setter commun distinct dans les builders existants. Conserver les
   anciennes signatures en les faisant rejoindre le même assemblage. Auditer
   les conflits legacy/composition avant modification ; ne pas choisir le
   gagnant en Java ou ignorer une déclaration commune surchargée invalide.
2. NavigationSections possède incremental (enum/ressources) et strategyKey
   statique. Ajouter le choix de réparation extensible comme bloc atomique
   distinct : clé/scratch/changedStates. La révision vient de l'unique
   NavigationRequest.repairRevision ; pas de deuxième révision ambiguë. Le bit
   externe INCREMENTAL, pas STRATEGY, autorise ce bloc. Vérifier les permissions
   avant scan/encodage de clé comme pour le choix statique existant. Refuser
   deux formes concurrentes incremental legacy / nouvelle sélection.
3. NativeNavigationProfile.forSections et NavigationSectionsWire doivent utiliser
   ResolveSectionsWithStrategies pour les choix statique et repair, en gardant
   les mêmes limites cumulatives wire et natives. Les anciens overloads n'ajoutent
   pas une seconde résolution. Une requête ne crée pas une réparation absente,
   ne relâche pas de contrainte physique et ne renouvelle aucune autorité/grant.
4. Exposer la provenance externe par un record de valeur (origine et révision
   choisie), distinct des origines internes de sections du snapshot repair.
   Réutiliser NavigationRequest.Origin. InspectRepairChoice est sa seule source :
   absence/Unsupported reste inconnue, aucune origine devinée depuis une enum
   ou la présence d'un snapshot technique. Valeurs possédées, sans nouveau handle.
5. Garder les rôles public/wire/ownership dans leurs familles. Auditer
   NativeProfileBuilder, ProfileCompositionWire, NavigationProfileWire,
   NativeNavigationProfile, NavigationSectionsWire et les rapports existants.
   Les deux clés common/profile passent les caps agrégés publics, y compris la
   déclaration commune surchargée. Pas de cap implicitement augmenté pour faire
   tenir le portage ni de tri/partage propriétaire Java concurrent du résolveur.

Alternatives rejetées : mélanger repair et clé de recherche statique, choisir la
priorité dans les setters Java, utiliser un enum fermé pour les extensions,
modifier les anciens layouts C, ignorer un commun invalide, réutiliser STRATEGY
pour autoriser la réparation, ou présenter une origine interne comme provenance
externe. Les caps logiques n'incluent ni heap/RSS/metadata FFM ni allocations hôtes.
Les formes publiques exactes doivent rester cohérentes avec les propriétaires
audités ci-dessus ; préciser ici tout ajustement technique avant sa modification.

Sources primaires relues le 11 novembre, au moins trois travaux indépendants :
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
(contrats/ownership),
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(ABI/records/lifetimes),
[Koenig/Likhachev D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)
(état et révisions incrémentales distinctes de l'exécution).
Les DTO, priorités et permissions exacts viennent du contrat natif RGN, pas des
articles. Reconsulter une source primaire adaptée si l'audit révèle un nouveau
choix ; aucun besoin d'approbation étape par étape dans le périmètre délégué.

#### Validation attendue et prochaine action

Auditer les propriétaires, fixer les détails de signatures, puis implémenter le
raccord commun/profil/requête et l'inspection de provenance. Inscrire le scope
effectif dans tools/test/DEVELOPMENT.md avant tests. Cinq catégories du nouveau
RepairLayerContract : composition, contracts, resources, ownership, publication.
Vérifier priorité/provenance, commun invalide même surchargé, grants/key bytes
exacts, permissions avant encodage, requêtes héritées, absence inconnue et refus
atomiques. Les clés common/profile/request doivent invoquer trois factories
réelles déléguées aux solveurs natifs, avec commandes/reçus Ground/Volume/mixte
et réparation engagée conservant l'autorité. Réutiliser les fixtures physiques
qualifiées ; les hypothèses Ground/Volume inchangées restent explicites, sans
inventer une plage dense d'IDs ou un test de remesh.

Régressions directes à préciser selon les owners effectivement modifiés : les
cinq IncrementalContextContract, cinq SearchLayerContract et les contrats de
sections/assemblage commun/profil existants. Vérifier leurs vrais entrypoints
avant d'annoncer le compte ; pas de campagne globale. Compiler hors ligne les
mêmes classes/FFM/bibliothèques Windows/Linux ; aucun rebuild C++ sans changement
natif, nouveau SDK, téléchargement ou sortie runtime implicite.

Après qualification, archiver contexte/décisions/preuves/limites dans docs/,
commiter/pousser l'unité puis auditer P40c contre son périmètre entier avant de
choisir la suite de T172. Ne pas fermer P40c sur les seules valeurs de provenance,
ni le backlog global sur une campagne ciblée. L'objectif Codex reste actif.
