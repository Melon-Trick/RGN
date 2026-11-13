# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif. Une qualification ciblée
ne qualifie ni une famille entière ni le produit.

## Tâche courante — T172 — Composition native et parité Java

### Action courante — P46 — Migration complète du binding vers JNI

#### Contexte et résultat requis

U03/U04/U05/U06/U07/U14/U25. Le DSL et les services restent C++ ; les bindings
doivent permettre la même composition sans deuxième moteur ou résolution Java.
Les headers font autorité. La sélection d'export ajoute des politiques sans
ressaisir signatures et champs. L'architecture est déléguée : documenter raisons,
alternatives, limites et au moins trois sources indépendantes pertinentes, puis
implémenter sans nouvelle approbation étape par étape.

Le [diagnostic multilangue](docs/architecture.md#generated-language-bindings) et la
[comparaison concrète RFUI](docs/architecture.md#rfui-binding-review) fixent les
frontières : produit natif, backend du langage, consommateurs applicatifs séparés.
La [famille des changements partagés](docs/build.md#generated-change-bindings)
est archivée avec ses preuves et limites ; poursuivre une autre famille réelle
du produit, sans nouveau prototype scalaire. JNI3 et C25 coexistent actuellement
dans rgn_java ; la migration publique complète et le retrait FFM/C restent requis.

#### Étape active — registres et extensions de recherche consommées

**Prochaine action concrète : implémenter la factory statique et sa query dans
la chaîne JNI réelle, en réutilisant les lecteurs de valeurs et de signatures.
Les informations structurelles nécessaires sont disponibles : ne pas prolonger
le frontend ou ajouter un nouveau prototype à leur place. Traiter le cleanup
d'un état retourné avant exception, même si Call conserve déjà une cause.**

NativeRegistries JNI ne fournit actuellement que les registres intégrés.
Les registres publics custom passent encore par C/FFM ; SearchAlgorithm.Workspace
expose notamment MemorySegment. Une migration doit donc représenter le workspace
et son expiration explicitement, pas simplement remplacer deux déclarations native.
Ne pas considérer les formes déjà éprouvées de callback synchrone comme une preuve
des factories conservées, de leur état par requête ou de leur délégation.

Commencer par une chaîne statique cohérente registre → factory → query → résultat,
dans le vrai produit, puis réutiliser ses mécanismes pour le registre incrémental
et ses opérations de mutation. Les deux restent requis par P46 ; aucune réduction
du produit aux seuls algorithmes intégrés. Définir les décisions précises après
lecture des owners/consumers, avant code. Préserver les contrats C++ de recherche
et leurs garanties ; ne pas déplacer un algorithme vers le support ou Java.

#### Décisions et contraintes du lot

- Conserver Clang pour lire les déclarations, les politiques d'export explicites
  et le backend SWIG/JNI qualifié. Extraire les conversions réellement communes
  lors de cette deuxième famille : pas de copie complète de changes.py par famille,
  de parseur C++ maison ou de deuxième inventaire de champs/signatures.
  Le [lecteur commun de valeurs](docs/architecture.md#binding-cpp-values) et sa
  [qualification](docs/build.md#binding-cpp-values) servent de base : aucun nom
  Java, signature JNI ou protocole d'owner dans son graphe. Les politiques JVM
  gardent enums fermés, identités et publication ; cette base ne livre pas les
  factories custom. Éviter une IDL de champs parallèle ou une IR universelle.
  La [lecture des signatures](docs/architecture.md#binding-cpp-callables) conserve
  les références, qualificateurs et propriétés explicites depuis Clang, sans
  body/adresse AST. Son garde refuse les overloads/membres non classés au lieu
  d'aplatir les opérations par nom. Réutiliser cette base ; elle ne prouve pas
  le cleanup runtime ni les garanties d'une extension hôte.
- Réutiliser NativeOwner, Call, CallbackDispatch, PMR et grants existants.
  La factory est conservée aussi longtemps que nécessaire ; chaque query possède
  son état distinct. Tracer les captures après fermeture du registre selon le
  contrat natif, sans GlobalReference oubliée ou racine parallèle.
- Distinguer contexte de callback, workspace conservé par la query et scratch
  temporaire. Les vues expirent avec leur owner/scope ; ni JNIEnv ni borrow ne
  traversent silencieusement un thread ou un retour. Les erreurs de callback et
  refus ignorés restent observables ; cleanup sans nouvelle tentative cachée.
  report() noexcept reste une lecture du snapshot natif, sans upcall hôte.
  Le résultat initial de State.report appartient au callback de création ; un
  échec après retour de State doit libérer cet état une fois et préserver la
  première erreur. Les erreurs de retirement sont contenues et observables :
  ne jamais lever après delete en laissant NativeOwner conserver un handle libéré.
- Les enfants délégués partagent les caps/grants natifs prévus, avec profondeur,
  nombre, clés et stockage explicitement bornés. Pas de copie du graphe par agent,
  renouvellement implicite de budget ou résultat partiel présenté comme succès.
- Séparer enregistrement mutable sérialisé et captures des consumers.
  Les garanties d'un algorithme hôte ne sont pas prouvées par son seul passage du
  protocole. Les résultats de recherche n'autorisent jamais seuls le mouvement.
- Ne pas convertir un handle C25 en peer JNI. Ne basculer les factories publiques
  qu'avec leurs consumers compatibles. Retirer ensemble glue, déclarations,
  registrations et sorties remplacés ; conserver les chemins encore consommés.
- Garder les sorties générées versionnées/vérifiées et la génération explicite,
  hors runtime. Mécanismes communs dans tools/bindings, politiques JVM dans leur
  backend ; le futur Rust ne dépend pas du header de projection JNI. Pas de module
  Rust vide, nouveau C ABI universel ou téléchargement implicite.

Alternatives écartées : reprendre l'entrée Java de RFUI comme contrat du kernel,
dupliquer l'adaptation manuscrite C/FFM en JNI, fournir seulement les builtins,
ou exposer une opération opaque/JSON pour masquer une méthode manquante.
Les sources ne suppriment pas les politiques de durée de vie à écrire et tester.

Sources primaires à confronter aux formes précises avant implémentation :
[Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html)
(déclarations réelles), [SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(typemaps, proxies et limites des directors),
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(références, threads et exceptions),
[draft ISO function](https://eel.is/c++draft/func.wrap.func)
(conservation de la factory et destruction),
[draft ISO memory_resource](https://eel.is/c++draft/mem.res)
(allocation et durée de vie de l'upstream).
L'inspection RFUI est une référence locale de frontières, pas une qualification
de notre génération multilangue. Trois pages du même outil ne comptent pas comme
trois travaux indépendants.

#### Qualification attendue

Fixer les commandes exactes dans tools/test/DEVELOPMENT.md avant exécution.
Tester seulement la famille changée et ses régressions directes, Windows puis
Linux JDK25/-Xcheck:jni, vraie bibliothèque rgn_java. Cinq catégories :

1. Génération/dérive : opérations et DTO issus des headers, forme inconnue refusée,
   sorties obsolètes retirées, vraies compilations Java/C++ et garde de version.
2. Composition/consumers : builtin et custom, query réelle après les fermetures
   permises, sources physiques et résultat natif, sans copie d'algorithme Java.
3. Ownership/scopes : états distincts, fermeture et erreurs partielles, références
   libérées, parent/scopes expirés, thread et réentrance refusés.
4. Ressources/délégation : caps nuls/exacts, workspace et scratch séparés, enfants
   sous le même crédit et refus ignoré conservé, sans retry ou renouvellement.
5. Erreurs/réparation : première cause de callback conservée, cleanup observé,
   mutations incrémentales et changements partagés lorsque ce consumer migre.

Ne pas compter la dernière catégorie incrémentale comme validée par le seul lot
statique. Les tests attestent le binding et le protocole, pas l'optimalité d'une
extension arbitraire. Aucune campagne globale ou nouveau SDK par essai.
Le défaut préexistant du scanner global de liens décrit dans docs/build.md reste
distinct de la qualification ciblée ; ne pas le déclarer corrigé sans preuve.

#### Cycle et ressources

Formatter C++ épinglé write/check et naming sur les commandes finales ; fichiers
modifiés non parsés explicites. Java format/tokens/idempotence/imports.
Réutiliser arbres, objets, bibliothèques, classes et outils ; pas de buildNative,
campagne, copie SDK ou archive brute. Sorties bornées et erreurs disque explicites ;
retrait des seuls fichiers possédés inutiles après contrôle canonique.
Préserver FlameGraph, Studio/fixtures, licences, worktrees et stashes.
Ne pas modifier/stager docs/edgn/steering.txt ni test/integrations/foxglove.

Après cette famille : autres collections et sous-chaînes, sources custom/sampler,
registration physique des permis et autres terminaux coordonnés, puis factories
et DSL publics. Le retrait FFM/C attend les derniers consumers migrés. Ne pas
réappliquer le stash ABI26 non qualifié ou le lot manuel retiré.

Après chaque unité validée : archiver contexte, décisions, sources, preuves et
limites dans les docs existantes, commit/push segmentés, puis remplacer ici le
bloc actif entier. Pas de journal de tâches closes ou de stratégie parallèle.
P46, le backlog 17/22 et l'objectif global restent ouverts jusqu'à leurs vrais
critères de fin.
