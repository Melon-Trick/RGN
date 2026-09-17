# ARCH-001 — Providers hôtes et révisions vérifiées

Windows ARM64, Release, LLVM-MinGW 20260826. Code final `a689575bb95ea308a0ecf65f0df2e5255ddfcff8`.
Référence comparative `f442e073882145acbde77e3e8e5c0733abc02b48`, conservée avec ses
headers et bibliothèques. Le comparatif couvre aussi le précédent lot de contrat
de plugins. [API et limites](../../../../docs/host_navigation_providers.md).

| Validation | Résultat |
| --- | --- |
| CTest complet, corpus externe Recast et éditeur | 144/144 |
| CTest minimal | 84/84 |
| Java FFM complet/minimal, layouts et callbacks | Passent |
| Parité des fonctions C | 163/163 |
| Spotless et Javadoc avec avertissements bloquants | Passent |
| clang-tidy, onze unités | Aucun diagnostic |
| jscpd, 734 fichiers, seuils inchangés | Aucun clone |
| AST, 971 fichiers / 5 446 méthodes | Aucun nouveau groupe substantiel de production exact ou normalisé ; 109 fichiers avec erreurs de parsing |
| 21 benchmarks historiques, ressources et contrôles référence/référence | 21/21 |

## Défauts reproduits

[Le même scénario](frame-cache-repro.cpp), compilé séparément avec les headers
et la bibliothèque de chaque version, échoue avec la référence : déplacer le
repère ou publier une nouvelle révision locale conserve le trajet en cache.
Le candidat invalide les deux entrées. [Avant](frame-before.log), [après](frame-after.log).
Le contrat natif vérifie aussi qu'une révision indisponible ne réutilise pas une
entrée déjà chaude de révision zéro.

Les tests C/Java couvrent callbacks concurrents, descripteurs copiés, rétention
par l'Engine après fermeture, statuts d'erreur, révisions changeantes ou en échec,
refus de fermeture réentrante et transmission de la politique complète. Ils
vérifient la frontière hôte ; ils ne certifient pas un algorithme tiers arbitraire.

Les premiers rejeux conservent deux échecs : le manifeste des nouveaux exports C
manquait, et Windows refusait `engine-setup` avant son démarrage. Après correction
du manifeste d'exports, seul ce refus restait. Le code Windows **740** est
[reproduit séparément](windows-before.json). Le manifeste `asInvoker` rétablit
l'exécution avec les droits de l'utilisateur ; [rejeu ciblé](focused.log), puis
rejeux complets finaux ci-dessus. Les premiers diagnostics de compilation,
Javadoc et clang-tidy sont conservés avec leurs corrections.

## Le benchmark précédemment indéterminé

Dans le [lot précédent](../plugin-query-20260917/README.md), `multi-domain`
mesurait 33,98 ms pour la référence, 33,59 ms pour le candidat et 39,63 ms pour
le contrôle du **même binaire de référence**. Ce contrôle dépassait 38,98 ms.
Le candidat était sous la limite ; la campagne restait indéterminée.

Un diagnostic borné de 26 lancements a séparé création de processus, communication,
attente et événements GC Python. Il n'a pas reproduit le pic initial ; sa cause
reste inconnue. Ce diagnostic n'est pas utilisé comme campagne d'acceptation.

Le comparatif après correction du cache passe les 21 scénarios, avec huit séries
alternées, mêmes workloads et mêmes seuils. `multi-domain` donne 25,62 / 25,90 /
25,14 ms dans cette campagne, pour une limite de 30,62 ms. Ces résultats relatifs
n'établissent pas un gain absolu par rapport à l'autre campagne et ne résolvent
pas rétroactivement REG-002.

## Preuves

[evidence.zip](evidence.zip) : **709 artefacts**, patch depuis la référence,
empreintes des sources et binaires, premières tentatives, résultats finaux,
mesures brutes et audits. CRC et chaque empreinte SHA-256 vérifiés.

SHA-256 : `6a32495099571976eff4635e83e94222a2ada9bf660f4e19f1be763db443c8b8`.

La campagne a mesuré l'arbre de travail achevé avant les commits de code ; son
champ Git candidat indique encore `d8672ab0`. Aucune source native n'a changé
entre la mesure et `a689575b`. Le manifeste conservé associe ce commit
aux sources, et les 42 empreintes de binaires de benchmark ont été revérifiées.

L'image native régénérée a été inspectée. Elle conserve la régression d'obstacle
et ses corridors ; elle ne représente pas les callbacks hôtes.

![Maillage, obstacles et corridors natifs](obstacle-3d.png)

ARCH-001 reste ouvert pour le writer complet, les services d'invocation de
politiques, planners hôtes, loaders/archives et le consommateur éditeur. Linux
et macOS ne sont pas certifiés par cette campagne Windows.
