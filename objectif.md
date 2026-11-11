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
et le produit complet restent la cible. Le DSL existe en C++ ; les bindings
ne constituent pas un second moteur ni une copie des algorithmes.

Consommer les propriétaires existants : [profil fluide natif](docs/kernel.md#native-profile-following-chain),
[capture et requête](docs/kernel.md#native-navigation-context),
[composition générale C/Java](docs/kernel.md#captured-source-composition-binding).
Le raccord incrémental Java dispose de son [audit de périmètre P40c](docs/kernel.md#java-incremental-parity-audit) ;
les [couches et leur provenance](docs/build.md#java-repair-layers) sont archivées,
commit ca65c289e poussé. Le grand DSL et les obligations globales restent ouverts.

### Action courante — P41 — Registre de smoothing extensible C/Java

#### Contexte et résultat requis

U05/U19/U25 demandent des stratégies nommées et composables, définies d'abord
par le C++. Le [registre C réutilisable](docs/kernel.md#smoothing-registry-transport)
rejoint maintenant le SmoothingRegistry natif, ses tokens et ses essais physiques.
Ses [24 contrôles ciblés et limites](docs/build.md#smoothing-registry-transport)
sont archivés ; commit 8ec8d57ab poussé. Le grand DSL et le backlog **17/22**
restent ouverts ; ce raccord natif seul n'est pas la façade Java.

#### Unité courante — P41b, réglages de passe et bindings Java

L'audit précédent du code courant constate :

- navigation.h expose RgnSmoothingRegistryInput/Report, create/add/inspect/destroy
  et PlanSmoothWithRegistry/SessionSmoothWithRegistry ; les anciens layouts ABI 11
  et callback HOST sont conservés.
- build.gradle.kts sélectionne explicitement les fonctions/records jextract.
  Les six entrées et deux nouveaux records ne sont pas encore sélectionnés.
  Conserver le même RgnNative, le plafond d'arguments 65 536, les distributions
  existantes et les mêmes destinations ; ne pas augmenter le cap implicitement.
- SmoothingWire.callback réutilise RgnSmoothingCallback et SmoothingPassHandle,
  avec CallbackStatus pour les exceptions. Le propriétaire Java actuel des plans/
  sessions doit rester unique ; retrouver les vrais fichiers par rg avant édition.
- SmoothingPassHandle fournit inspect/phase/keep/shortcut/reshape contraint, garde
  thread/arena et borne les transferts de knots par le scratch natif déclaré.
  Il doit rester la capacité commune aux callbacks HOST et enregistrés.
- SmoothingPassInfo expose seulement état/cursor/work/scratch/reshape. Le natif
  SmoothingPass.settings donne aussi la sélection ordonnée, maximumAttempts/Span/
  Models/FixedJunctions/OutputBytes/Passes et les paramètres gradient/natural.
  maximumConfigurationBytes est une limite de conversion du transport, pas un
  champ de SmoothingSettings natif : ne pas inventer sa valeur dans l'inspection.

#### Décisions de direction et prochaine action

Relire les sources primaires, puis fixer les signatures exactes ici avant code.
Dans le périmètre délégué :

1. Compléter la lecture de configuration d'une passe par une extension C additive,
   sous token emprunté : paramètres scalaires et choix ordonné à clés extensibles.
   Réutiliser les codecs/records de valeur existants quand leurs unités et présence
   correspondent, sans réinterpréter une enum fermée comme registre complet.
   Borner toute copie variable (clés/nombre de passes) et conserver les erreurs/
   durée de vie. Ne pas renvoyer un réglage de transport comme une valeur native.
2. Générer les stubs complets Windows/Linux dans le module existant. Ne pas
   écrire de downcalls concurrents manuels ou dupliquer les DTO générés.
3. Ajouter une façade SmoothingRegistry publique dans motion/smoothing, son
   propriétaire runtime dans sa famille et les seules conversions dans transport.
   Réutiliser l'interface SmoothingPass.Strategy et le gestionnaire de pass existant,
   pas un deuxième moteur de smoothing ou un owner parallèle de plan/session.
4. Le registre natif est emprunté pendant smooth, pas capturé au contexte. Les
   callbacks/stubs/user Java sont retenus jusqu'au destroy natif réussi. Refus de
   close/add imbriqué ou mauvais thread ne ferme aucune arena. Les exceptions
   restent attribuées à l'opération/au plan, pas à un diagnostic global partagé.
5. Exposer le terminal natif à NavigationPlan et NavigationSession sans retirer
   les overloads HOST existants ; éviter une surcharge de même arité ambiguë pour
   null. Les clés viennent du profil fluide C++/Java existant. Ordre et doublons,
   grant partagé, capacités physiques et publication atomique restent natifs.
6. Quotas publics : ceux de setup du registre et ceux du pass pour les transferts.
   Le compteur logique du registre garde ses exclusions documentées, sans promesse
   heap/RSS. Aucun réglage, retry, allocation de sortie ou croissance de grant caché.

Comparer avant de fixer les détails : inspection scalaire + clé indexée contre
snapshot variable, partage du gestionnaire de pass existant contre callbacks ad hoc,
terminal nommé distinct contre surcharge ambiguë. Le registre possédé réutilisable,
l'emprunt synchrone et les gardes C ont déjà leur [justification](docs/architecture.md#smoothing-registry-transport).
Ne pas les rouvrir sans problème concret découvert dans les sources.

Sources primaires indépendantes à relire pour les détails nouveaux :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(ABI, upcalls et lifetimes),
[Core Guidelines I.1/R.1/R.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
(contrats et ownership),
[ROS 2 Parameter design](https://design.ros2.org/articles/ros_parameters.html)
(lecture cohérente et rejet par leur propriétaire). Les signatures et compteurs
RGN viennent du code audité ; ces sources ne prescrivent pas notre API.

#### Validation et fin de l'unité

Fixer le scope effectif dans tools/test/DEVELOPMENT.md avant tests. Cinq catégories
significatives : composition de callbacks builtin/personnalisés et paramètres,
contrats physiques/refus atomiques, ressources exactes, ownership/callbacks,
publication de plans/sessions puis commandes/reçus. Réutiliser les fixtures
qualifiées Ground/Volume/mixte quand les terminaux modifiés les touchent ; aucun
ordinal dense Ground inventé et aucune physique Minecraft annoncée hors serveur.

Régressions limitées aux gestionnaires de pass, codecs et owners modifiés.
Le socle P41a donne les cinq CTests du registre et les deux contrats Volume/mixte
si du code C++ de passe change ; ne pas rejouer toutes les recherches incrémentales.
Les arbres, JDK, jextract, bibliothèques et classes existants sont réutilisés.
Pas de nouveau build tree/SDK/caches de rapports ou téléchargement implicite.

Si du C++ change, format épinglé et naming sur les unités modifiées via les bases
existantes ; signaler les fichiers non parsés. Ne pas annoncer de performance
sans mesure comparable ; pas de profil global pour du transport sans changement
de calcul. Préserver docs/edgn/steering.txt et test/integrations/foxglove.

Archiver décisions/sources/limites/preuves dans docs/, commit/push de l'unité,
puis remplacer ce bloc par la suivante. Ne fermer P41 qu'après audit de sa parité
entière ; ni T172 ni l'objectif global ne se ferment sur cette tranche.
