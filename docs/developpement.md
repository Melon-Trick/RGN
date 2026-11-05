# Développement par objectif et tâches

## Cycle demandé par l’utilisateur

L’objectif Codex suit [objectif.md](../objectif.md), seul contexte d’exécution
courant. Le [cahier des charges](../cahier_des_charges.md) porte les exigences,
et [remaining.md](../remaining.md) reste le backlog global.

Chaque tâche décrit son contexte, son périmètre, ses décisions et leurs raisons,
les alternatives, sources, validations attendues et prochaine action.
Identifier exigences utilisateur, recommandations et décisions approuvées.
Le brainstorm reste applicable dans son ensemble : chaque tranche indique les
exigences qu'elle matérialise et les limites encore ouvertes. Une démo ne réduit
pas le périmètre ; un rappel utilisateur ne devient pas une nouvelle demande
d'autorisation. Vérifier la frontière convenue avant d'ajouter une API ou un
comportement. Si le code s'en écarte, corriger ce portage et ses consommateurs ;
demander un arbitrage seulement pour une intention produit manquante ou un
changement du périmètre convenu.
Les choix techniques ont au moins trois sources solides, sans compter plusieurs
pages d’un même travail comme des preuves indépendantes.

Le 5 novembre, l'utilisateur délègue les choix d'architecture dans le produit
convenu : ne plus demander une validation à chaque étape. Documenter le contexte,
la décision, au moins trois sources indépendantes pertinentes, les alternatives,
les limites et la qualification, puis réaliser. Une nouvelle API ou un choix
d'ownership n'est pas à lui seul une porte d'approbation. Demander un arbitrage
seulement si l'intention produit manque ou si le périmètre convenu doit changer.
Cette délégation ne transforme ni une source en preuve du code ni un test ciblé
en qualification de tout le produit. Elle remplace la revue systématique préalable.

À la fin d’une tâche validée : conserver dans `docs/` son contexte, ses décisions,
résultats, preuves et limites ; commiter l’unité ; puis remplacer entièrement
son bloc dans `objectif.md` par la prochaine tâche. Ce fichier ne devient ni
un journal ni une liste de tâches closes. Regrouper les réalisations par sujet,
sans nouveau Markdown par essai. Git conserve les versions précédentes.

## Formatage C++ commun

À la demande de l'utilisateur, le style LLVM existant du dépôt est appliqué par
**clang-format 22.1.8**, version épinglée dans `.clang-format-version` : quatre
espaces, 100 colonnes, méthodes/contrôles dépliés. L'ordre des includes/using et
le contenu des commentaires/littéraux sont préservés. S90/LLVM, S91/Google et
S18/Core Guidelines NL motivent l'outillage uniforme, sans adopter toutes leurs
conventions ni considérer le formateur comme une preuve sémantique.

```text
python tools/format_cpp.py --write
python tools/format_cpp.py --check
./gradlew formatCpp
./gradlew checkCppFormat
```

Sous Windows : `gradlew.bat`. L'outil utilise le binaire installé, ou le même
script/configuration dans WSL si aucun formateur Windows n'est disponible.
Chemin explicite : `--formatter`, variable `RGN_CLANG_FORMAT` ou propriété Gradle
`rgn.clangFormat`. Version différente refusée ; aucun téléchargement automatique.
Ces tâches de développement ne sont pas une dépendance du build du produit.

Périmètre : include/src/tests C++ RGN des deux produits. Recast repris, vendor,
références, intégrations, templates et fichiers générés sont exclus. Parmi 132
fichiers sélectionnés, 129 sont reformattés ; leur séquence de caractères non
blancs reste identique à Git. Ce garde-fou et l'idempotence ne prouvent pas à eux
seuls la sémantique C++. Compilation/package/consommateur SDK kernel et modèle
Studio passent sur Windows/Linux ; desktop Windows reconstruit et help vérifié.
Aucune campagne de solveurs ou nouvelle qualification graphique n'est déduite.
L'édition utilisateur de steering est conservée hors commit. Les preuves de
navigation antérieures restent liées à leurs commits, avant changement de lignes.
Preuve bornée : [manifest et quatorze logs de validation](evidence/format-cpp.zip)
(24 806 octets), base `92ce2212a`, empreintes avant/après pour les 129 fichiers.
Les commandes Gradle write/check passent ; write est ensuite idempotent.

## T01 réalisée — mise en place du pilotage

**Contexte.** Le moteur ancien est retiré. L’utilisateur demande un objectif
Codex lié à un Markdown, une tâche courante expliquée et une documentation
des réalisations hors de ce contexte actif.

**Résultat.** Objectif Codex créé et actif, pointant vers `objectif.md`.
Les règles de transition ci-dessus sont reprises dans `AGENTS.md`. Les liens
d’entrée et le contrôle documentaire prennent en compte ces deux fichiers.
Les décisions de cette tâche appliquent directement le protocole demandé ;
elles ne choisissent ni l’organisation C++, ni un binding, ni un algorithme.

**Validation.** Rejeu ciblé par
`python tools/test/development.py --scope refoundation` : cinq catégories de
contrôle structurel, sans compilation du moteur ou campagne de navigation.
La création réelle de l’objectif est vérifiée par l’outil d’objectif Codex.

**Limites.** Ce pilotage ne qualifie pas à lui seul l’architecture ou les bindings.
L’accord T02 est documenté dans [l’architecture](architecture.md), et la
réalisation T03 du build dans [son propriétaire](build.md).
La première reprise T04 du shell graphique et ses limites sont documentées
dans [Studio](studio.md). Les contrats T05 sont désormais
[approuvés](navigation.md) ; le parcours navigable reste à réaliser et qualifier.
La géométrie commune T06 est [qualifiée comme valeurs](kernel.md), sans navigation.
T07 ajoute [A* et les ressources partagées](kernel.md#recherche-et-ressources-communes-t07),
qualifiés sur graphes et consommateurs installés. T08 ajoute
[Ground public et son adaptateur](kernel.md#ground-public-t08), vérifiés sur
trois corpus et leurs éditions. La [fermeture des grands contours](kernel.md#fermeture-des-contours-et-fin-de-t08)
et les refus sont qualifiés : T08 est terminé. T09 qualifie ensuite le
[premier parcours natif observé](kernel.md#observed-execution), avec ses modèles,
génération Ground, recherche commune et application physique par un hôte de test.
T10 qualifie la [tranche Ground de Studio](studio.md#scene-edits) : scène 3D,
corps appliqué et observé, commandes/interruption, éditions admises après arrêt,
révisions/refus et parcours modifié. Ses preuves CPU/mémoire/FlameGraph et fenêtres
D3D11 sont conservées dans le propriétaire Studio ; les limites coplanaires et
l'absence de clic manuel automatisé sont explicites. Le contexte et les décisions
de cette tâche restent dans la documentation Studio, pas dans le contexte actif.
T11 qualifie le [provider Volume et son graphe relié à A*](kernel.md#volume-search),
avec ancrages exacts, données manquantes et ressources bornées. T12 passe aux
mouvements de vol réellement validés et observés avant leur raccord Studio.
Le [parcours natif Volume et son arrêt/maintien](studio.md#free-control-native)
sont ensuite qualifiés dans leur hôte physique de développement. T12 termine le
[raccord au Studio commun](studio.md#volume-studio), avec scène Volume éditable,
provider substituable et preuves ciblées ; Minecraft reste ouvert. Aucune qualification multi-agent
n'est déduite de Ground ou d'un graphe de points.
T13 termine ensuite [catalogue et profils natifs](kernel.md#movement-profile-resolution),
puis leur [consommation Studio](studio.md#movement-profiles) et le retrait de
MovementRegistry. Contrats, décisions, preuves et limites restent dans ces deux
propriétaires ; objectif.md passe à la stratégie statique suivante, sans journal.
T14 ajoute ensuite [Dijkstra dans le même noyau statique qu'A*](kernel.md#dijkstra),
avec cinq catégories par stratégie, parcours natifs et packages qualifiés.
La tâche suivante prépare le contrat de réparation et sa composition future
multi-agent ; elle ne réintroduit pas des sessions ou un CBS par anticipation.
Le dépôt distant est privé, constaté avec `gh repo view Melon-Trick/RGN
--json isPrivate,visibility,url`. Ce constat de visibilité ne modifie aucune
licence existante et ne publie pas un nouveau kernel.
