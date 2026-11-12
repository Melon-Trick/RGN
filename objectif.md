# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md).
[Backlog global](remaining.md) : l'objectif reste actif jusqu'à sa réalisation
complète, sans réduire son périmètre à une sous-tranche qualifiée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P43e — Adaptation d'un Volume hôte

#### Contexte et résultat requis

U09/U19/U25 : ressources légères communes, précision et bindings fidèles au C++.
Les ressources construites, leur partage et l'[import Ground](docs/build.md#host-ground-topology-import)
sont archivés avec leurs décisions/limites dans docs/. ABI actuelle **15**.
Le backlog reste **17/22**. L'[audit](docs/kernel.md#geometry-source-parity)
conserve ouverts le Volume externe et les opérations unitaires ; ne pas fermer
U25 ou le grand DSL sur une sous-tranche.

Rendre utilisable une implémentation hôte du contrat Volume dans les requêtes
directes et les contextes simples/mixtes existants. Aucun rebuild SparseVolume,
classifier de remplacement, handle vide ou copie de navigation en Java.
Conserver révision, doubles locaux, statuts, présence, interruption, travail et
scratch. Les modèles/validateurs physiques et le sampler par corps restent requis.

#### Faits relus et décisions à finaliser avant code

- Volume natif porte revision/bounds/origin/settings/fullyKnown/statistics et
  locate/cell/visit/classify. Ses requêtes reçoivent WorkContext, et les trois
  dernières un plafond scratch explicite. Les IDs sont sous révision ; fullyKnown
  ne certifie pas Free ; arrêt d'un sink n'est jamais READY pour une énumération
  incomplète. Lire tous les consommateurs et les contrôles numériques existants.
- RgnVolume possède shared_ptr<const Volume>. Les contextes capturent cette valeur.
  Le build actuel ne retient pas son classifier ; la destruction du handle peut
  donc être indépendante des contextes. Cette garantie ne s'applique pas
  automatiquement à de nouveaux callbacks persistants.
- Modèle existant à réutiliser : rgnHostMovementModelDestroy refuse avec
  AuthorityUnresolved quand des dépendants possèdent le modèle ; sa façade garde
  l'arena FFM ouverte après refus. GeometryHandle ne ferme le handle qu'après
  succès natif. SourceCompositionWire.Resources ne garde aujourd'hui que des
  borrows temporaires, et ne retient aucune arena géométrique.
- Choix de propriété privilégié pour le Volume externe : owner confiné explicite,
  fermeture refusée tant que des captures vivent, arena/callbacks conservés après
  refus et fortement retenus par leurs consommateurs Java. Réutiliser les owners
  existants, sans global arena, cleaner arbitraire, pointeur nu après close ou
  propriétaire de navigation parallèle. Confirmer tous les chemins de capture
  simples/mixtes et de destruction avant de figer le DTO.
- Alternative : lease avec libération finale sur dernier shared_ptr. Plus souple
  à fermer mais exige protocole de release, thread et arena propre. Ne pas ajouter
  ce mécanisme seulement pour reproduire la fermeture indépendante du build.
  L'emprunt durable non possédé et la reconstruction SVO sont exclus.
- Adaptateur natif du contrat Volume, métadonnées immuables et callbacks complets ;
  stabiliser révision, erreurs/exceptions et refus reentrant. Les callbacks de
  requête doivent consommer le même work/scratch via les mécanismes scopés
  existants, sans renouveler un grant. Tous les champs et branches doivent servir.
  Ne jamais publier une cellule mal formée ou présenter une réponse partielle
  comme une énumération complète. Définir le mapping des refus avant code.
- Ressources : distinguer contrôle natif mesuré, stockage hôte déclaré, mémoire
  temporaire et wire VM/RSS. Auditer les agrégats de statistiques/capture actuels :
  des compteurs de l'hôte ne deviennent pas une mesure de payload natif alloué.
  Pas d'énumération/copie complète du volume à l'ouverture d'un agent.
- Toute extension ABI change ensemble définitions, probes, FFM et consommateurs.
  Arguments jextract actuels : **63682 octets par OS**, cap **65536** inchangé.
  Faire le préflight réel ; ne retirer aucune API pour loger une extension.
  Documenter les choix nouveaux, leurs alternatives/limites et sources avant code.

#### Sources primaires indépendantes reconsultées

[Core Guidelines F.27](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rf-shared_ptr)
pour la propriété partagée,
[Oracle Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
pour durée de vie et confinement des stubs/segments,
[Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html)
pour distinguer transport C et responsabilité de libération du producteur.
Ces sources motivent l'analyse de lifetime ; aucune implémentation Arrow intégrée,
aucune dépendance nouvelle et aucune preuve de sécurité de notre code déduite
des seules références. Compléter les sources pour les décisions de validation
spécifiques aux requêtes après lecture des consommateurs réels.

#### Validation, stockage et prochaine action

Avant exécution, inscrire le scope exact dans tools/test/DEVELOPMENT.md :
trois à cinq catégories significatives, avec une représentation hôte différente
du SVO construit. Métadonnées/queries et révisions ; refus/quotas et interruptions ;
ownership/fermeture/retirement ; consommation physique simple/mixte, profils/corps,
plans/sessions, commandes et reçus. Régresser seulement les composants modifiés,
avec probes ABI, formatter et naming C++ ciblé/non parsés explicites, Java propre.

Arbres/objets/bibliothèques/outils existants, cibles explicites ; aucun SDK ou
rapport brut supplémentaire, aucune campagne Kernel/Studio/Paper. Relinker les
tests nécessaires et retirer leurs sorties inactives. Préserver steering.txt,
foxglove, licences, références, sources utilisateur et FlameGraph.

Prochaine action : terminer l'audit des consommateurs Volume et des owners FFM,
fixer ici les signatures et mappings sourcés, puis implémenter l'adaptation et
ses vrais consommateurs. Archiver le résultat dans docs/, commit/push segmentés,
remplacer tout le bloc courant par la suite. Les autres obligations de parité
ne disparaissent pas après l'import.