# Catalogue de clés et audit des chaînes — 23 octobre 2026

ARCH-001, base `4b6ff4f9`. Le catalogue Studio est partagé entre lecture et écriture,
avec constantes C++ par format et noms Python issus de la même déclaration.
Les noms sauvegardés, schémas, ABI1.138, budgets et décisions restent conservés.
Ce lot ne reprend pas l’objectif général remaining, toujours suspendu.

## Résultat et cinq catégories de preuve

| Catégorie | Périmètre réellement vérifié |
| --- | --- |
| Inventaire transversal | 12 677 chemins suivis classés ; 3 120 fichiers code/config analysés, 81 206 lexèmes de chaînes. Les 5 805 occurrences candidates sont des pistes lexicales, pas autant de défauts. Inventaire figé avant migration des clés. |
| Contrat du catalogue | 14 formats, 511 noms de champs, 908 usages C++ dans 16 fichiers ; 19 macros/152 membres déclarés. Douze tests positifs/négatifs dans le garde final (rejoué directement après son renforcement des écrivains) : dérive de génération, membre renommé, clé brute/absente, source étrangère et ancien header refusés. |
| Compilation et consommateurs | 18/18 contrats Windows, desktop et entrées ImGui de cohorte ; 17/17 Linux headless. Scènes, acteurs, formations, dynamiques, rapports, CBS exact/borné, placement et campagne Python inclus. Dix-sept tests des outils de scopes passent séparément ; Clang compile les codecs réunis. |
| Équivalence et publication | 18 168 tokens C++ conservés après expansion des clés, 16 fichiers ; AST Python identique après expansion des deux noms de rapport. Par OS, 524 cas du codec : 512 sous-ensembles de champs et 12 entrées malformées ; sorties avant/après identiques. Les refus conservent valeur, adresses et capacités de la cible publiée. Memcheck du probe Linux : 243 602 allocations/libérations, zéro erreur/fuite. |
| Compatibilité historique | Par OS, 131 rapports de formation avant/après conservent chaque octet hors valeurs des neuf champs CPU existants ; 56 Windows et 56 Linux restent intégralement identiques. Les tests métier restent indépendants du catalogue ; aucun attendu de test remplacé par une constante de production. |

Le catalogue n’introduit aucun dispatch, réglage, état mutable ou nouveau propriétaire
de mouvement. Les constantes ont le type `const char[N]`, comme les anciens
littéraux, avec durée de vie statique. Les lecteurs et écrivains restent dans
leurs propriétaires ; préparation privée et publication finale sont inchangées.
Les chemins remplacés de clés copiées sont retirés. Chaque constante C++ générée
est consommée ; les anciens headers générés sont refusés par le garde.

## Audit et décisions

| Famille | Décision et état |
| --- | --- |
| Noms de champs JSON Studio | Catalogue livré dans `tools/editor/serialization/keys.json` ; C++ privé par format, rapport Python partagé. Même texte sauvegardé, pas d’enum global. |
| Champs dérivés de macros | Les 19 macros restent propriétaires de leurs opérations ; 152 noms de membres sont catalogués et surveillés. Un renommage nécessite une revue de compatibilité. |
| Champs dynamiques | Visiteurs `dynamics_fields.h` et table `layer_catalog.h` déjà partagés : indexés par chemin, pas recopiés dans un second générateur de comportement. |
| États/modes fermés | Conserver enums et catalogues natifs existants : verdict, modes CBS, budgets et prédiction. Les codecs sont des frontières de conversion ; aucune liste algorithmique recopiée dans Java. |
| `RunFailure::code` | Dette ouverte de typage : `hasOnlyStallFailures` compare encore `"stalled"` pour autoriser la continuation diagnostique. Introduire un type de cause propriétaire et son nom de rapport stable dans un lot séparé ; préserver les refus inconnus et les diagnostics. Aucun résultat erroné reproduit par cet audit. |
| Couches Studio | Dette ouverte : `LayerDefinition::name` est à la fois libellé UI et clé sauvegardée. Séparer identité de format et présentation en conservant les anciennes clés. Les 22 couches sont déjà centralisées dans leur table. |
| Valeurs omises anciennes | `"fixed"` a un contrat explicite de compatibilité ; `"exact"` et `"priority"` sont aussi des valeurs de codec existantes. Les conserver ici ; nommer/qualifier leurs politiques historiques avant tout changement de défaut, distinct de la centralisation des clés. |
| Diagnostics, UI, CLI, ABI, fichiers | Conserver leurs contrats propriétaires. Les deux candidats `Echelle`/`Escalade` sont des sorties d’affichage, pas des décisions par texte. `--view`/`--inspect` et les domaines sont des frontières contrôlées ; le loader Java examine la propriété OS externe. Ne pas fermer les identifiants de plugins/modèles extensibles par un enum. |

Un enum représente un ensemble fermé de valeurs nommées ; une clé d’objet JSON
reste un identifiant du format. C’est la distinction appliquée ici, cohérente avec
les [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#enum2-use-enumerations-to-represent-sets-of-related-named-constants)
et la [documentation de conversion enum de Nlohmann](https://json.nlohmann.me/api/macros/nlohmann_json_serialize_enum/).
Aucune nouvelle conversion enum avec fallback implicite n’est introduite.

## Couverture, limites et reproduction

Le recensement lit 2 056 fichiers de production, 699 tests/fixtures, 199 outils,
75 fichiers de configuration/build et 91 fichiers natifs importés classés à part.
Il écarte sans lecture 3 847 chemins externes, 5 408 preuves historiques, quatre
sorties générées, 297 autres fichiers et le document protégé. Les chaînes brutes
sont comptées ; leur contenu interne et la résolution C++ ne sont pas un AST global.
L’analyse heuristique est complétée par une revue des frontières de production
ci-dessus ; elle ne signifie pas revue manuelle de chaque chaîne du dépôt.

Le SDK natif/C, les bindings Java et `config/` sont inchangés depuis la base.
Leurs campagnes générales, anciens benchmarks et Recast ne sont pas répétés pour
ce remplacement de clés Studio sans modification algorithmique. Les deux ports
Studio sont recompilés ; la campagne GUI Windows utilise de vraies entrées de
contrôle, sans nouvelle qualification interactive générale.
L’essai Linux initial a été interrompu avant rapport final : il ne compte comme
aucun passage. La reprise achevée est la seule campagne Linux comptée ici.
Un lancement direct du garde Python a aussi été refusé par les permissions du
répertoire temporaire de la sandbox ; le même garde passe avec un scratch dans
le workspace, puis sous CTest. Le premier contrôle d’includes a révélé la collision
de nom `avoidance_motion.h` : les sorties utilisent maintenant le suffixe
`_keys.h`, sans assouplir le garde. Ces essais ne sont pas des passages qualifiés.

Ce lot n’établit ni perfection globale, ni nouveau gain CPU/mémoire, ni solution
des neuf grands refus Ground. ARCH-001/PLAN-001 et les deux dettes de typage ci-dessus
restent ouverts. La migration des propriétaires identifiés reste qualifiée dans
son [lot antérieur](../architecture-migration-20261023/README.md).

La preuve retenue contient le recensement initial (avec hashes et classification),
les sources avant/après et leur comparaison, les reçus natifs, les rapports CTest
et les 524 JSON historiques bruts, compressés. `qualification.json` indexe les
artefacts. Vérifier avec `python verify.py --current` depuis le dépôt.
Le script d’inventaire retenu décrit le recensement sur la base ; ses anciens
comptages ne sont pas présentés comme une nouvelle qualification globale du HEAD.

Retour de développement :

```sh
python tools/editor/serialization/catalog.py --check
python tools/test/development.py --scope editor-serialization
```

Composer aussi les scopes de la fonctionnalité lorsqu’un format de politique change.
