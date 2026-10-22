# Préfixes impossibles et parcours de développement partagé

PLAN-001 / ARCH-001, 22 octobre 2026. Référence native figée :
`856575afb35404c95816f5a4c93be37cbe6aa67f`. Travail sur `main`, seul.
**108/212 cases cochées, 104 ouvertes, 11 tickets actifs et neuf grands Ground
encore ouverts.** Ce lot ne qualifie pas toutes les fonctionnalités du projet.

Le noyau réutilisait déjà un refus géométrique de préfixe, mais visitait et
comptait toutes les permutations équivalentes du suffixe. Avec 64 membres, un
quota fini pouvait donc expirer sans changer de premier membre. Désormais, le
suffixe d'un préfixe refusé est ordonné décroissant avant `next_permutation` :
la recherche rejoint directement le premier ordre hors du sous-arbre exclu.
Seul un `noPath` ordinaire, gardé après callback, provenant d'un port déclarant
la stabilité des préfixes autorise ce saut. Les autres ports restent consécutifs.
Un refus de ressource/source/contrôle reste final ; un certificat final négatif
n'exclut pas un préfixe plus court. Le certificat complet reste obligatoire.

Le tableau de refus `rejected_` et sa comparaison disparaissent. Deux tableaux
d'indices restent admis au lieu de trois. L'ordre admissible lexicographique,
le débit physique/géométrique cumulé, les observations et la publication sont
conservés. Aucun mode, ABI, défaut, quota, marge ni algorithme Java n'est ajouté.
Les coûts et limites sont commentés dans l'implémentation : tri O(S log S) pour
un suffixe de S membres, exclusion de S! visites prouvées redondantes ; le pire
cas reste factoriel si les refus ne surviennent qu'aux ordres complets.

## Cinq catégories de validation

| Catégorie | Preuve retenue et limite |
| --- | --- |
| Noyau et correction | Témoin rouge compilé contre le SDK complet parent : deux essais échouent avant le correctif. Régression permanente à 4/8/64 membres ; 5 038 comparaisons exhaustives contre une énumération indépendante, tous préfixes/profondeurs/ordres de 2 à 6 membres ; 144 variantes géométriques historiques. Même premier ordre admissible et certificat final obligatoire. |
| Ports, contrôles et sécurité | 12 variantes à quatre membres par port C++/C11/Java, même résultat `[1,0,2,3]`, deux essais, cinq candidats et un certificat. C++ vérifie aussi les occupations complètes dans la table native. Anciens contrats de contrôles, ressources, exceptions, réentrance et ports non réutilisables conservés. |
| Ressources | Client fraîchement compilé et lié aux deux SDK complets : 721/5 041/40 321→2 ordres pour 7/8/9 membres ; mêmes candidats et ordre. Scratch admis 168/192/216→112/128/144 octets. Memcheck du noyau : 31 053 allocations/libérations, 1 236 068 octets cumulés alloués, zéro erreur/fuite. Il n'exécute pas Studio/Jolt. Aucun gain CPU global ou borne RSS revendiqué. |
| Consommateurs et développement | Campagne élargie 51/51 par OS et FFM/publication, puis 15/15 par OS et FFM/publication dans le nouveau retour `stationary-cohort-core` composé avec `bindings`. Cinq cibles propriétaires, huit contrats seuls, 15 avec bindings. Le propriétaire C++ et le port C11 disposent enfin d'un scope court explicite ; les parcours Studio larges restent distincts. Neuf tests Python de sélection/composition passent. |
| Non-régression | 21 clients de benchmark protégés recompilés, liés aux archives complètes figées/candidates : 20 binaires identiques. `navigation-engine` diffère et passe les métriques fonctionnelles ainsi que la comparaison temporelle à huit échantillons et son contrôle. Un dépassement initial **de référence** `ground-streaming` (342,673 ms > 320 ms), pendant les autres campagnes, est conservé ; trois répétitions isolées référence/candidat passent ensuite le même contrat. Neuf paires de rapports historiques conservent tous leurs faits hors CPU, dont les grands échecs à 61/23/25 arrivées. Le rapporteur historique est la référence complète conservée du lot précédent, identifié par hash, sans prétendre à une reconstruction exacte de HEAD. |

Les premiers retours courts avaient 15/15 contrats natifs mais Spotless refusait
le formatage Java ajouté ; ces rapports restent conservés. Les reçus
`final-windows-green.json` et `final-linux-green.json` identifient les validations
finales. Clang 22 compile les quatre unités C/C++ examinées ; le noyau et les deux
unités de tests C++ passent la revue tidy stricte ciblée. La revue C11 complète
conserve ses diagnostics, notamment le macro de test `CHECK`/`fprintf` et les
anciens imports/variables : aucun passage statique global n'est annoncé.
ARCH-001/LINT-002 restent ouverts.

## États réellement arrêtés et limitations ouvertes

Neuf captures Windows sont rejouées après le correctif, avec les scènes inchangées,
la marge 0,05, le ledger 2 Mio, un ordre et 16 384 pas physiques totaux. Six
freinages s'arrêtent et conservent les 64 occupations ; les trois captures 272
refusent avant publication. Les six transferts au repos refusent toujours.
Tous les faits et poses physiques des neuf pipelines initiaux sont identiques
au parent ; le replay diagnostique indépendant reconstruit exactement le travail de la
tentative réelle, restaure le ledger et ne publie ni ne donne un essai gratuit.

| État / ordre | Échec du candidat natif | Travail physique supplémentaire |
| --- | --- | ---: |
| 128 direct | Première cible occupée par un membre encore à sa pose initiale ; 2 contrôles géométriques, aucune expansion | 0 |
| 128 inversé | Même cause, autre identité physique bloquante | 0 |
| 128 mélangé | Même cause sur le quatrième candidat, après trois préparations complètes | 2 357 |
| 256 direct | 23 candidats complets, quota physique restant atteint pendant le suivant | 14 272 |
| 256 inversé | 27 candidats complets, quota physique restant atteint pendant le suivant | 14 272 |
| 256 mélangé | `noPath` du routeur fini sur le quatrième candidat, sans extrémité occupée ; 262 expansions, 90 638 contrôles | 1 881 |

Les 2 112 pas du freinage initial sont déjà débités. Aucun second ordre n'est
autorisé par le saut des sous-arbres quand le grant n'en accorde qu'un.
La préparation sérielle maintient les membres ultérieurs à leur départ et les
précédents à leur arrivée : elle peut exclure des solutions simultanées. Un
`noPath` de ce producteur ne prouve pas une impossibilité MAPF. Le correctif ne
résout donc aucun des neuf grands Ground et ne clôt pas une case de `remaining`.

Les travaux sur [PBS](https://publications.ri.cmu.edu/searching-with-consistent-prioritization-for-multi-agent-path-finding)
motivent l'examen des dépendances et des limites de la priorité sérielle ; ce
correctif n'implémente pas PBS. Les résultats sur
[SIPP avec contraintes kinodynamiques](https://ojs.aaai.org/index.php/AAAI/article/view/26453)
rappellent qu'une extension temporelle doit conserver accélération/freinage ;
ils n'autorisent pas un arrêt instantané ou une transplantation sans certificat.

Prochaine action : contractualiser les dépendances spatiales entre occupations
initiales/finales dans les services communs, puis la progression couplée sous
les mêmes contrôles. Aucun ordre lié à un nom de scène ni hausse cachée de quota.

![Deux captures réellement arrêtées, transferts toujours refusés](rested-refusals.png)

Image générée avec `tools/visualization/render_reservation_execution.py`, inspectée :
échelles spatiales communes ; points = premières poses, étoiles = dernières poses
au repos, traits = vitesse mesurée, tirets = limite de l'agent. Z est montré
séparément. Les couleurs distinguent des trajectoires et se répètent ; elles
n'identifient pas des groupes ou des priorités.

## Reproduction et intégrité

```sh
python tools/test/development.py --scope stationary-cohort-core --scope bindings --publication --build build/Windows/editor
python tools/test/development.py --scope stationary-cohort-preparation-headless --scope initial-braking --scope bindings --publication --build build/Linux/editor-headless
python test/benchmarks/reports/rested-routability-20261022/verify.py --current
```

[Manifest](manifest.json), [archive](evidence.zip), [vérificateur](verify.py).
L'archive retient les clients, commandes, rapports/refus, sources qualifiées,
comptages, rapports de revue/mémoire et l'image. Les archives SDK et rapporteurs
restent sous `build/rested-routability-20261022/reference/`, avec leurs hashes ;
les fichiers sans rapport de l'utilisateur et Foxglove sont exclus.
