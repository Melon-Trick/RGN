# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif. Une qualification ciblée
ne qualifie ni une famille entière ni le produit.

## Tâche courante — T172 — Composition native et parité Java

### Action courante — P46 — Basculement public des queries et registres

#### Contexte et résultat requis

U03/U04/U05/U07/U14/U25. Les [queries JNI et sources hôtes](docs/build.md#jni-raw-queries)
sont maintenant la dépendance de cette étape. Le DSL, les algorithmes et leur
configuration restent C++ ; les façades Java composent ces mêmes propriétaires.
La [frontière multilangue](docs/architecture.md#generated-language-bindings) et
la [comparaison RFUI](docs/architecture.md#rfui-binding-review) restent applicables.
La refonte ne constitue pas encore un SDK JNI complet.

SearchQuery.open utilise maintenant l'owner JNI ; son [raccord et sa qualification](docs/build.md#jni-public-static-query) sont archivés.
IncrementalQuery.open et SearchChanges utilisent encore les owners FFM.
SearchRegistry/IncrementalRegistry.create retournent aussi ces owners ; leurs
open custom consomment NativeSearchQuery/NativeIncrementalQuery. L'inspection des
consommateurs trouve NavigationRegistryBindings, qui emprunte ces registres pour
les fabriques publiques NavigationContext. Un remplacement isolé du registre
casserait ces contextes ou conduirait à mélanger C25 et JNI.

**Prochaine action concrète : raccorder les fabriques NavigationContext et leurs
consommateurs publics aux mêmes propriétaires JNI, avec les rôles de registre
statique et incrémental sélectionnés explicitement. Puis basculer ensemble les
fabriques SearchRegistry/IncrementalRegistry/IncrementalQuery/SearchChanges et
retirer leurs anciennes chaînes effectivement remplacées.**
Les [adaptateurs incrémentaux/batch](docs/build.md#jni-public-incremental-adapters)
et les [contrats de registres](docs/build.md#jni-public-registry-adapters) sont
les dépendances qualifiées de ce raccord, pas un SDK public déjà basculé.
Ne pas repartir dans une étude du frontend ni clore P46 sur ces seuls adaptateurs.

#### Décisions et contraintes

- Réutiliser NativeRawQuery/NativeRegistries, les rapports/codecs/callbacks générés,
  NativeOwner/Call et leurs grants. Les façades publiques adaptent des valeurs et
  composent, sans algorithme, résolution de profil ou politique de mouvement Java.
  Pas de peer JNI déguisé en handle C25, table d'adresses ou root concurrent du
  même registre. Un objet garde un seul propriétaire natif.
- Confronter SearchQuery/IncrementalQuery et SearchRegistry/IncrementalRegistry à
  leurs tests publics et consumers réels avant changement. Préserver sources,
  révisions/IDs, copies, capacités update/reanchor/refresh, diagnostics, quotas,
  erreurs, fermeture et thread/réentrance. Distinguer statut d'opération, phase
  du solveur et erreur historique ; un refus du candidat garde les anciennes
  données/grant, pas une validité dans un monde physique nouveau.
- Définir la conversion des caps et métriques publiques depuis la projection JNI.
  Les tailles fixes viennent des contrôles publiés ; ne pas inventer de valeur
  comportementale ou confondre un ancien layout C avec la mémoire JVM. Décrire
  explicitement les champs sans équivalent. Si un contrat est insuffisant,
  corriger son propriétaire avec sources et tests plutôt que fabriquer un chiffre.
- Les causes sont transférées seulement après construction entière du résultat
  Java ; fermeture partielle/secondaire une fois et diagnostic observable.
  Ne pas changer le publisher/Call partagé pour contourner une façade manquante.
  Une recherche brute n'accorde ni admission, ni exécution, ni validité du corps.
- Basculer les consumers d'un registre ensemble. NavigationRegistryBindings et
  les fabriques NavigationContext exigent les owners JNI de géométrie, modèle,
  catalogue, profil et contexte correspondants : examiner leur fermeture de
  dépendances et raccorder les façades utiles sans copie d'algorithme ni détour
  via les anciens transports. Le DSL doit garder la même composition native.
- Retirer les anciens fichiers, imports, déclarations/registrations, tests/scripts
  et exports seulement après leur dernier consumer effectif. Vérifier build/CI/
  intégrations avant suppression ; aucun launcher vers un ancien binaire.
  Ne pas réappliquer l'ancien stash ABI26, restaurer un vieux moteur ou annoncer
  un retrait C/FFM alors qu'il reste consommé.

Raisons : la parité interne seule ne fournit pas les builders utilisables par
l'application ; la migration doit faire disparaître les anciennes chaînes
atteignables. Les références de géométrie/profil/registre doivent partager leurs
vrais propriétaires natifs. Alternatives écartées : garder deux roots par
registre pour satisfaire des casts FFM, recopier le transport, reconstruire les
algorithmes en Java ou remplacer les opérations par du JSON. Les callbacks,
records et exports nouveaux éventuels repartent des lecteurs/émetteurs communs.

Sources indépendantes à confronter aux contrats précis :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, exceptions, threads),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(politiques de génération, typemaps et limites),
[Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html)
(déclarations communes) et
[ISO PMR](https://eel.is/c++draft/mem.res)
(durée de vie des ressources). Aucune source ne prouve le code RGN.
Les choix d'architecture dans le produit sont délégués, sans nouvelle approbation
à chaque étape ; demander seulement une intention produit manquante ou un vrai
changement de périmètre.

#### Frontières pour le raccord restant

Le [raccord statique et le garde commun](docs/architecture.md#jni-public-static-query)
sont les dépendances qualifiées de la suite : garder une seule autorité de
réentrance entre chemins transitoires, sans dépendance JNI vers plan.h/C25.
Les getters de valeurs copiées restent purs. Réutiliser ces mécanismes plutôt
que recréer un propriétaire ou détecter les erreurs par texte d'exception.

La [relecture RFUI](docs/architecture.md#rfui-binding-review) au commit local
e73ccd6ca4e53b6b68d95c7e24018d89b0fd293d confirme les frontières produit natif,
binding et aides applicatives, les conversions/gardes communs et le retrait
des sorties orphelines. Son entrée Java/fragments C++ ne génère pas une API Rust
depuis le C++ ; RGN garde donc les contrats/lecteurs natifs et les politiques JVM
dans son backend. Les sources gdx-jnigen, Clang et SWIG motivent cette distinction.
Un classement de dossiers seul ne remplace pas le retrait des anciens consumers.
Les façades de géométrie/modèle/catalogue/profil/contexte doivent conserver leurs
vrais propriétaires JNI déjà disponibles, sans recopier un algorithme.

#### Qualification et fin de tâche

La [préparation incrémentale](docs/architecture.md#jni-public-incremental-adapters)
est la dépendance du raccord restant, pas son achèvement. SearchChanges est
partagé aussi par les queries custom FFM ; pas de fabrique choisie implicitement,
copie de batch par session, cast JNI/C25 ou nouveau terminal public alternatif.
Les adaptateurs partagent déjà QueryReports et les tailles/métriques C++ du batch.
Les fabriques publiques doivent basculer avec leurs consumers de registre/contexte.

Les [garanties de capture et diagnostics des registres](docs/architecture.md#jni-public-registry-adapters)
sont qualifiées : les préserver dans les vrais contextes et leurs descendants.
L'API publique accepte deux rôles indépendants, alors que NativeContext consommait
un bundle NativeRegistries. Préserver la sélection qualifiée par
captures typées des mêmes registres, sans copie de maps ou root de registration
concurrent. Les rôles absents gardent leur sélection intégrée explicite. Les
owners JNI internes conservent leur fermeture indépendante ; les façades publiques
gardent le refus de close tant que des captures subsistent.

Examiner la fermeture de dépendances des fabriques de contexte : géométries
Ground/Volume/composition/source hôte, modèles/catalogues/profils, agent request,
plans/sessions et autorités consommés par le DSL. Les propriétaires JNI existent ;
les façades doivent les composer réellement, sans réutiliser des peers C25 ni
reconstruire les algorithmes ou les batches. Les getters de diagnostics sont purs,
les causes par query distinctes de l'historique des registres ; une erreur de
protocole est latched, pas une route valide après exception ignorée.

Sources indépendantes à appliquer à ce raccord : [ISO shared ownership](https://eel.is/c++draft/util.smartptr.shared.obs),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html). L'observation des captures par
use_count appartient au confinement actuel, pas à une synchronisation multithread.
Alternatives écartées : registre miroir, casts C25/JNI, maps recopiées, propriétaire
d'algorithme Java ou suppression d'une capacité pour réduire la fermeture à migrer.

La [sélection indépendante des registres dans les contextes JNI](docs/architecture.md#jni-context-registry-selection)
est qualifiée avec ses consumers directs. Réutiliser sa valeur C++/codec généré,
les captures et métriques réelles ; ne pas recréer cette sélection dans les
façades. La prochaine action reste le raccord public complet indiqué plus haut,
puis la bascule des fabriques et le retrait de leurs anciennes chaînes.

La [façade GroundMesh complète sur JNI](docs/architecture.md#jni-public-ground-adapter)
et ses captures physiques sont qualifiées. Réutiliser son owner, ses contrôles
générés et ses empreintes logiques, sans copier le mesh ni réintroduire C25.
Ground et Volume composent maintenant leurs vrais owners JNI. Poursuivre la
fermeture modèles/catalogues/profils/demandes/plans/sessions.
Les fabriques ne basculent qu'avec leurs consumers ; garder P46 entier.

La [façade VolumeGeometry sur JNI](docs/architecture.md#jni-public-volume-adapter),
ses quotas de provider et ses captures physiques sont qualifiés. Réutiliser les
contrôles générés, le vrai QueryContext et le refus de close public sous capture.
La prochaine dépendance est le raccord modèles/catalogues/sélections puis profils,
demandes/plans/sessions et DSL dans la même chaîne. Les fabriques publiques ne
basculent qu'avec leurs consumers, et l'ancienne chaîne disparaît après son
dernier usage effectif. Ne pas clore P46 sur les deux façades de géométrie.

Le [raccord sampled/Hosted et les captures JNI](docs/architecture.md#jni-public-model-adapter)
sont qualifiés. Réutiliser BoundModel, le résolveur typé et le producteur controls
unique, sans recopier modèles ou callbacks. Les budgets publics et les données
copiées restent bornés dans le raccord des profils et de leurs consommateurs. Les [lectures/captures catalogue](docs/architecture.md#jni-catalogue-projections)
appliquent maintenant les plafonds transmis, avec contrôles générés et garde JNI4.
Réutiliser ces contrôles et la conversion canonique, sans métrique inventée ni
plafond nul illimité. Les bornes build/inspect/share et la sélection de setup
sont raccordées ; poursuivre le profil et ses consommateurs. Les sélections
publiques ont un contrat de setup distinct des quotas de résolution
de profil : préserver cette séparation et les configurations explicites.
Les demandes/plans/sessions et le DSL restent dans la même fermeture de P46.

Le [catalogue/sélection public sur JNI](docs/architecture.md#jni-public-catalogue-adapter)
est qualifié avec ses consommateurs natifs. Prochaine action : adapter le profil
public (création/dérivation/partage/inspection, requêtes et modèles) sur NativeProfile,
avec ces BoundSelection comme inputs, puis les contextes/demandes/plans/sessions
de la même fermeture. Réutiliser ses Settings/Overrides/Input/SetupLimits et
conversions typées ; conserver les paramètres et politiques du DSL C++ existant.
Utiliser l'entrée native commune pour débiter la capture de sélection et la
construction sous le même grant et les quotas explicites ; aucun budget par
défaut ou renouvelé, aucune résolution Java. Vérifier aussi les captures
de choix de steering et les registres du profil, sans un second propriétaire.
Les fabriques restent liées à leurs derniers consumers avant bascule atomique
et retrait effectif C/FFM. Ne pas clore P46 sur cette façade.

L'[entrée de profil avec setup et grant natif commun](docs/architecture.md#jni-profile-setup-grant)
est qualifiée. Le convertisseur captureSelection est commun à NativeSelection
et au constructeur NativeProfile ; utiliser cette surcharge pour le builder
public afin de ne plus gérer deux grants ou un peer intermédiaire en Java.
Les caps de snapshot sont explicites et les métriques sont celles des vrais
propriétaires. La capture séparée reste requise par ses consommateurs actuels.

Prochaine action concrète : confronter NativeProfile.Input/Settings/Overrides
aux déclarations publiques du builder (ProfileComposition.Settings,
NavigationSections, choix steering et sélections), puis raccorder leur traduction
typée et leurs rapports sans recréer la résolution en Java. Préserver tous les
terminaux de NavigationProfile (requêtes, plans/sessions et steering) dans la
fermeture de migration ; aucune méthode factice ou capacité retirée pour faciliter
la bascule. Les contextes et leurs registres doivent recevoir le même profil JNI.
Ne pas présenter l'entrée de création seule comme une façade publique complète ;
fabriques/DSL et retrait C/FFM restent les critères entiers de P46.

La [sélection différée partagée](docs/architecture.md#jni-deferred-profile-algorithms)
est qualifiée : AlgorithmKey sert au builder existant et au profil JNI, les
clés canoniques restent C++ et le writer FFM est isolé. Réutiliser cette valeur
pour le raccord de la couche profil/request et des sélections de réparation/
smoothing ; ne pas recréer un catalogue Java ni un autre descripteur par backend.
Garde courante JNI9/C25, classes/lib construites ensemble. Les littéraux restent
extensibles et la famille d'un builtin est vérifiée dans son rôle.

La prochaine action demeure la traduction entière des déclarations/rapports du
profil public et de leurs captures de steering, puis ses contextes et terminaux,
sous les propriétaires JNI existants. Settings n'est qu'une dépendance de ce
raccord : préserver les politiques de profil/request, source/repair/provenance,
les quotas publics et toutes les opérations de NavigationProfile. Les derniers
writers/exports C25 sont encore consommés et ne peuvent être supprimés isolément.
Ni ce lot ni une sélection d'enum ne clôturent P46.

Les [stratégies/réparations par couche](docs/architecture.md#jni-profile-algorithm-layers)
utilisent le même ValuesReader.algorithm et AlgorithmKey ; permissions avant
conversion, provenance et quotas restent natifs. Garde courante JNI9/C25.
Réutiliser ces types et ne pas restaurer les records publics FFM dans l'entrée JNI.

La [déclaration smoothing commune](docs/architecture.md#jni-profile-smoothing-selection)
est qualifiée avec les vrais consumers et caps. Réutiliser SmoothingSelection,
Parameters/AlgorithmKey et ProfileControls généré, sans convertir un diagnostic
en entrée avec un plafond inventé. La garde courante est JNI9/C25.

Prochaine action concrète : poursuivre la traduction entière des déclarations et
rapports du profil public, avec les captures de steering et tous ses terminaux.
Avant de prolonger les projections manuscrites, confronter les champs répétitifs
aux producteurs Clang/valeurs/lecteurs existants et dériver leurs représentations
avec politiques explicites de copie/owner/borrow. Réutiliser ces mécanismes pour
la famille profil, sans parser C++ ad hoc, table Java de clés ou deuxième schéma
qui ressaisit les signatures. Documenter les cas non représentables et les traiter
au propriétaire. La génération des valeurs déjà couvertes ne rend pas la famille entière
générée. Préserver les limites/permissions/causes et l'autorité native ; raccorder
le profil entier puis contextes/demandes/plans/sessions/DSL, retirer les anciennes
chaînes après leurs derniers usages. P46 et l'objectif global restent actifs.

La [projection générée des statistiques](docs/architecture.md#jni-profile-generated-statistics)
est qualifiée. Réutiliser ProfileStatistics et les codecs des phases issus du
producteur existant, en préservant leurs identités publiques vérifiées ; ne pas
restaurer NativeProfile.Statistics ni ses listes de champs/signatures JNI.
La garde courante est JNI9/C25, le profil public entier reste à raccorder.

La [composition indépendante des choix JNI](docs/architecture.md#jni-independent-steering-choice)
est qualifiée : NativeRegistry compose NativeChoice sans faux profil, acquisition
publique de la seule branche, caps cumulés Reader, vues QueryScope et premier
échec préservés. Les recettes valident aussi leur vrai registre custom sans le
cloner ni retenir ses callbacks. Réutiliser ces mécanismes et ChoiceControls
généré ; la garde courante est JNI9/C25.

Prochaine action concrète : raccorder les terminaux physiques indépendants aux
mêmes choix, avec toutes les opérations des façades SteeringRecipe/Program.
Confronter SteeringPhase.prepareRecipe/prepareProgram, NativeSteeringPhase et le
terminal kernel à NativeSteeringExecution.create (actuellement basé sur profil).
Conserver l'autorité native unique, les grants, observations, confirmations,
arrêts et limites des contrats existants ; ne pas retirer preparePhase pour
publier une façade partielle, ni fabriquer un profil pour obtenir sa mécanique.
Dériver les nouvelles projections de leurs contrats C++ avec les producteurs
existants. Puis raccorder le profil public entier et ses captures, contextes,
demandes/plans/sessions/DSL ; retirer les anciennes chaînes après leur dernier
usage effectif. Ni les préférences indépendantes ni les tailles générées ne
clôturent P46 ou le backlog global.

Avant exécution, fixer les commandes et régressions directes exactes dans
tools/test/DEVELOPMENT.md. Vrai produit rgn_java, Windows/Linux JDK25/-Xcheck:jni,
seulement la famille modifiée et ses consumers directs ; trois à cinq catégories :

1. Composition publique réelle : intégrés/custom, sources, copies et réparations,
   puis contextes/profils et chaînage natif, aucun consumer reconverti vers C25.
2. Contrats/compatibilité : types publics, statuts/erreurs/capacités/révisions et
   métriques documentés ; garde du chargeur et sorties générées vérifiées.
3. Ownership/scopes : captures après fermeture permise, null/exception et première
   cause, cleanup une fois, refus thread/réentrance/borrow expirant.
4. Ressources : caps nuls/exacts, crédit cumulatif, sortie complète ou vide,
   mémoire bornée sans retry, renouvellement ou reconstruction implicites.
5. Mutations/consumers : refus avant entrée/adoption, erreur après adoption,
   grant candidat et batch partagé, résultat physique sans publication périmée.

Réutiliser arbres/objets/bibliothèques/classes/outils ; javac -h seulement pour
les déclarations native modifiées et seul rgn_java avant les JVM. Pas de nouveau
SDK par tentative, campagne kernel/Studio ou archives brutes. Formatter C++
write/check et naming ciblé avec bases existantes ; fichiers modifiés non parsés
explicites. Java format/tokens/imports/idempotence. Préserver licences, FlameGraph,
Studio, worktrees, docs/edgn/steering.txt et test/integrations/foxglove.

À la fin : documenter contexte/résultats/limites dans docs/, commit/push cohérent,
puis remplacer ce bloc. Les autres familles/sous-chaînes publiques, sampler,
registration physique des permis, terminaux coordonnés et retrait final C/FFM
restent requis. Ne pas déclarer P46 ou l'objectif complet à la livraison d'une
seule façade ou d'un sous-ensemble facile à qualifier.
