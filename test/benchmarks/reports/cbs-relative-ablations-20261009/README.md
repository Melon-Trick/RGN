# Ablations du relatif et du guidage EES

9 octobre 2026. **Aucun prototype intégré.** Ce lot conserve des expériences
négatives qui éliminent des pistes de correction ; il ne qualifie pas les
retours refusés comme des arrivées. Les quotas restent 1 000 000 contrôles,
4 096 nœuds et 64 Mio, facteur 1,25, mêmes scènes et configurations physiques.

Trois premiers probes utilisent la référence native antérieure à la correction
de propagation (`51ed8725…`). Le départage et le modèle utilisent la référence
après correction (`70aa2324…`, main `db4bf9ad`). Les hashes complets et commandes
figurent dans chaque `inputs.json` et [receipt.json](receipt.json). Ne pas
comparer directement leurs compteurs en oubliant cette différence de base.

## Résultats des cinq expériences

| Probe privé | Périmètre | Résultat |
| --- | --- | --- |
| Sans raffinement matching | Quatre retours24 | Un mixte arrive, trois refus au million. Trois catalogues conservent exactement leurs dix métriques ; ordre échoue à la garde de conservation, admissions208→218 et pic5122136→5129072 octets. Ce helper n'est donc pas établi sans effet ou inutile. |
| Borne unaire seule | Quatre retours24 | Un mixte arrive avec229810 contrôles au lieu de462728 ; standard/ordre/repère restent refusés au million. Les admissions au refus augmentent ; aucune correction générale. |
| Premier conflit canonique | Quatre retours24 | Un mixte arrive avec551980 contrôles au lieu de462728 ; trois refus au million. Cette sélection remplace seulement le sélecteur EES privé du probe. |
| Départages inspirés d'EECBS | Retour24 standard uniquement | Refus au million. Pas de verdict sur les autres variantes ; aucun ordre changé dans main. |
| Modèle régulé et instrumenté | Contrôle standard sans régulation, puis quatre retours24 régulés | Le contrôle conserve les dix métriques actuelles. Avec régulation : mixte arrive avec464496 contrôles, contre458120 actuellement ; standard/ordre/repère restent au million. |

Les 18 replays conservent les audits de sortie et capacités : quatre arrivées
et quatorze refus sûrs, sans publication partielle. Pour les refus, les corps
restent à l'arrêt : cela ne qualifie pas une exécution dynamique réussie.
Les reçus des campagnes concernées restent explicitement `all_passed: false`.

Le contrôle de conservation du retour ordre sans matching **a échoué**. Son
message, les deux jeux de métriques et `passed: false` sont conservés dans
`rejected_controls`. Aucun seuil changé ; le prototype reste exclu de production.

## Ce que mesure le modèle

Le modèle RGN retourne la borne admissible si l'erreur moyenne de distance
atteint un. L'essai conserve le coût moyen appris et emploie alors un dénominateur
0,1 ; il ne modifie ni les certificats ni les budgets. La variante et ses
compteurs vivent uniquement dans le header du binaire privé. Une variable
privée d'expérience choisit la régulation ; ce n'est pas une option du SDK.

| Retour24 | Estimations | Replis au dénominateur non positif | Résultat régulé |
| --- | --- | --- | --- |
| Standard | 239 | 2 | Refus, mêmes dix métriques que le contrôle non régulé |
| Mixte | 63 | 8 | Arrivée, travail légèrement augmenté |
| Ordre | 224 | 2 | Refus |
| Repère | 229 | 0 | Refus |

Le refus du repère se produit sans aucun repli de ce type. Ces mesures ne
soutiennent pas cette hypothèse comme cause principale des trois blocages.
Elles ne prouvent pas l'équivalence de tous les scores intermédiaires ni celle
d'autres distributions de problèmes.

La [publication EECBS, sections3.3–3.4 et4](https://jiaoyangli.me/files/2021-AAAI-1.pdf)
décrit la sélection sous borne de coût et l'estimation apprise ; la vérification
de [la source des auteurs à06ec7058](https://github.com/Jiaoyang-Li/EECBS/blob/06ec70585dc4ad73177580a4ef91138335fd4d24/src/CBSHeuristic.cpp)
montre une régulation globale conservant le coût appris quand le modèle de
distance diverge. La règle EECBS de sélection sous coût réel correspond à
l'adaptation RGN ; remplacer arbitrairement ce coût par l'estimation serait
une autre expérience. Aucune bibliothèque, classe ou implementation de leur
solver n'est copiée dans RGN.

## Quatre contrôles du diagnostic

1. Isolation binaire : cinq compilations strictes d'un objet privé, relink isolé,
   source/archive/runner principal conservés lors de chaque construction.
   Comparaison fraîche des 384 payloads de chaque archive avec main : seul
   `navigation_cbs_reservations.cpp.obj` diffère. [Preuve](archive-isolation.json).
2. Contrôles de métriques : quatre comparaisons exactes de dix valeurs passent ;
   la cinquième comparaison sans matching échoue et reste négative. Framework
   `regression.core.compare_metrics`, aucune tolérance ajoutée.
3. Contrats de consommateurs : 18 entrées/hashes, réglages, quotas, arrivées ou
   refus typés, sorties vides au refus et audits de corps contrôlés. Un échec
   d'arrivée reste distinct de ces invariants de sortie.
4. Modèle : cinq relevés natifs complets retenus ; le contrôle instrumenté sans
   régulation est identique au candidat main sur les dix métriques du catalogue.
   Les observations de modèles temporaires sans échantillon sont exclues de la
   table, mais restent dans les logs bruts.

Ces contrôles n'ajoutent pas de tests de production ou de qualification globale.
Les tests CBS/Recast25, coordination41/Java et corpus exhaustifs du correctif
de propagation restent [dans leur rapport](../cbs-closed-departure-20261009/README.md).
Ils ne sont pas réannoncés comme une nouvelle campagne après ces expériences.

## Action suivante et limites

Le borné1,25 arrive sur les dix mêmes grands scénarios actuellement ; les
retours standard/ordre/repère utilisent824671/908022/908595 contrôles, contre
trois plafonds d'un million en EES. Le pic scratch de ces trois EES est environ
4,9 Mio, sous64 Mio : ce sont des refus de travail, pas de mémoire.

La prochaine mesure cible les bornes préparées à l'admission : distinguer le
travail des nœuds retirés, des nœuds encore en file et des nœuds écartés. La
préparation différée WDG des auteurs motive cette mesure ; son adoption ici
reste conditionnée aux contrats de propagation, de clé canonique et de borne
globale. Les essais différés RGN déjà rejetés pour
[suradmission/mémoire](../cbs-lazy-bound-rejected-20261004/README.md) et
[absence de grands progrès](../cbs-deferred-preparation-refused-20261008/README.md)
restent obligatoires : ce profil viserait le nouveau guidage EES, sans réactiver
ces essais. Ne pas supprimer les caches ou remplacer la préparation sans cette
preuve. Aucun gain CPU, modèle universel, progrès exact large, GUI interactive,
autre plateforme ou clôture de PLAN-001/ARCH-001 n'est démontré.

`build_probe.py`, `replay_probe.py`, `check_archives.py` et `retain_report.py`
se lancent depuis la racine et utilisent les arbres de validation sous `build/`.
Les entrées historiques et leurs sources sont retenues dans les rapports
précédents. Les trois premiers probes ne retenaient pas encore tous les hashes
des headers CBS ; le modèle et le départage les retiennent. Les probes ne sont
ni des modes publics ni des variantes à distribuer ; les headers privés `.txt`
sont des preuves lisibles exclues de la compilation. Aucun nouveau clone,
worktree ou mapping VCS de l'IDE n'a été ajouté.
