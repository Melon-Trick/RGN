# Ground : distinguer refus de candidat, délai et non-arrivée

3 novembre2026 — PLAN-001 / ARCH-001 / KIN-001 / REG-002, production `bb259113c`.
Diagnostic Windows ciblé, sans changement de production intégré. Les neuf grands
refus restent ouverts ; aucune nouvelle case de `remaining` n'est cochée.

## Décisions réellement refusées

Une trace temporaire décompose les courts-circuits de `tryPair`, sans changer
leur ordre, les appels d'oracle ou les quotas. Chaque événement est rapproché
des poses natives par identité binary32, pas par proximité géométrique.

| Témoin | Événements | Refus de certificat de groupe | Paires acceptées |
| --- | ---: | ---: | ---: |
| Identité | 1274 | 794 | 20 |
| TranslationXY | 1163 | 798 | 8 |
| TranslationZ | 1028 | 754 | 7 |

Les refus de certificat sont des conflits, pas des interruptions ou épuisements
de quota. Ils concernent surtout la paire candidate :792/794,792/798,746/754.
Les identités locales sont celles de l'enregistrement séquentiel du solveur,
distinctes des noms des acteurs. La trace distingue aussi refus de première
commande, de profil complet, proposition absente et inéligibilité.

Deux versions de trace et leurs restaurations conservent exactement les trois
sorties natives hors champs CPU :12 replays audités. La première sortie CLI a
intercalé son unique footer stdout dans stderr ; l'analyse retire uniquement ce
footer exact pour reconstituer la ligne, en conservant les logs bruts. La seconde
version sépare les streams.24 événements Z ont plusieurs pas possibles parce que
les deux poses se répètent ; aucun pas unique n'est inventé pour eux.

## Deux hypothèses numériques non intégrées

Les essais proposent des commandes intermédiaires entre la première commande du
profil certifié et la préférence, puis utilisent les mêmes contrôles physiques,
de mérite sur profil entier et de remplacement atomique. Aucun rayon, budget,
seuil de qualité ou délai de stagnation n'est changé.

| Ordre de l'essai | Identité | TranslationXY | TranslationZ |
| --- | --- | --- | --- |
| Raffinement après chaque paire | réussite853 | réussite862 | refus470 |
| Passe complète historique avant raffinement | réussite871 | refus468 | réussite856 |

La seconde variante passe aussi rotation90°871, translationY867 et(1,1)870 ;
translationX reste refusée470 et(64,32)468. Les11 replays passent l'audit de sûreté,
mais ces résultats ne résolvent pas tous les repères. L'essai par paire sur Z
garde le même horizon470 sans arrivée et augmente prévisions129842→286854 et
contrôles de paires40069→143981. Ce n'est pas un gain CPU ou une qualification
globale. Les deux patches restent uniquement comme preuves rejetées dans l'archive.
Le code et les signatures originaux sont restaurés, effectivement recompilés,
avec égalité des objets concernés avant/après.

## Le petit témoin n'est pas un blocage permanent démontré

Avec le binaire original, l'option existante `--observe-stalls` garde les scènes
exactes et les refus, mais continue l'observation sous son contrat explicite.
Elle ne réinitialise pas le moniteur et ne transforme pas l'échec en réussite.

| Témoin | Fin observée | Événements d'arrivée | Repos terminaux observés | Verdict |
| --- | ---: | ---: | ---: | --- |
| Identité | 869 | 4 | 4 | succeeded |
| TranslationXY | 878 | 3 | 4 | failed |
| TranslationZ | 862 | 2 | 4 | failed |

Les préfixes de trajectoire restent exactement ceux des refus antérieurs468/470.
Une autre observation change explicitement la seule fenêtre publique de stagnation
de1,25s à5s : quatre événements d'arrivée, `succeeded`, aux mêmes horizons869/878/862.
Trajectoires complètes et compteurs d'intentions sont identiques à l'observation
originale ; seuls les diagnostics liés au moniteur diffèrent. Cette configuration
diagnostique est conservée et étiquetée, jamais substituée aux fixtures initiales.
Les six replays sont sûrs ; aucune clôture au délai1,25s n'en découle.

Le moniteur mesure une amélioration du reste de route avant une échéance, pas
l'immobilité absolue ni l'impossibilité de trouver une trajectoire. `RunExecution`
possède l'arrêt du protocole d'observation ; il reste distinct des commandes,
certificats, publications et de l'autorité du mouvement. Ces parcours sont
kinématiques, sans qualification d'une transaction physique d'hôte externe.

## Neuf grands cas : mêmes entrées et refus conservés

Les neuf scènes du corpus courant sont reprises octet pour octet. Aucun réglage
n’est modifié ; seul le drapeau explicite d’observation est ajouté. Tous les
préfixes natifs restent identiques aux captures historiques jusqu’à leur refus.
Les neuf audits de sûreté passent, mais tous les verdicts restent `failed`.

| Cas | Pas | Arrivées enregistrées | Repos terminaux | Non terminés |
| --- | ---: | ---: | ---: | ---: |
| forward-counterflow64 | 1800 | 8 | 12 | 52 |
| forward-doorway64 | 1800 | 22 | 25 | 39 |
| forward-island64 | 1800 | 23 | 26 | 38 |
| reverse-counterflow64 | 1800 | 8 | 11 | 53 |
| reverse-doorway64 | 1800 | 19 | 21 | 43 |
| reverse-island64 | 1800 | 22 | 24 | 40 |
| shuffle-19-counterflow64 | 1800 | 8 | 10 | 54 |
| shuffle-19-doorway64 | 1800 | 21 | 24 | 40 |
| shuffle-19-island64 | 1800 | 20 | 22 | 42 |

![Observations des neuf foules](nine.png)

Vert : événement d’arrivée enregistré ; rouge : repos terminal après un refus,
sans événement d’arrivée ; orange : non terminé. Même effectif64 et mêmes axes.
Les refus initiaux restent conservés même si un corps termine ensuite.

L'observation prolongée ne démontre pas une impossibilité globale ou un blocage
permanent. Le problème restant est la progression collective dans ce budget de
simulation, distincte du simple délai du petit témoin. Ne pas reprendre une
réécriture CBS ou intégrer les raffinements rejetés à partir de ces seuls faits.
Suite : examiner les conflits persistants des non-terminés et le contrat de
coordination entre pairs ; les réservations sont désactivées dans ces scènes.
Toute reprise/cohorte doit conserver permission, freinage physique, crédits,
provenance et publication, sans retry ou renouvellement implicite.

## Vérification et stockage

Huit exécutions du seul CTest Windows `intent-progress` passent pendant les essais
et restaurations ; aucun nouveau passage Linux, Java, GUI ou benchmark de
performance n'est revendiqué. Les quatre premières tentatives de policy privée
échouent avant compilation ; leurs erreurs sont retenues. La recette corrigée
réutilise le catalogue officiel avec une sélection explicite d'un seul test et
du reporter. Aucun garde n'est assoupli.

`evidence.zip` et `manifest.json` conservent sources, recettes, sorties, journaux
rouges/verts, empreintes des objets et conteneurs intermédiaires développés sans
doublons. Le scratch estimé32MiB a atteint35 115 493octets après les trois captures
de continuation ; le garde a détecté ce dépassement. `storage-variance.json`
le conserve, puis les payloads clos sont compactés et vérifiés. Les neuf grands
cas sont ensuite archivés et retirés un par un, avec un seul rapport brut vivant.
Arbre SDK configuré réutilisé, aucun clone SDK ou binaire dupliqué ; retrait final
du seul propriétaire consigné dans `retirement.json` après vérification.

```text
python -B -X utf8 test/benchmarks/reports/ground-stall-causality-20261103/verify.py --current
```

Le vérificateur authentifie les payloads, restitutions et comparaisons ; `--audit`
rejoue uniquement les audits indépendants des captures de ce diagnostic.
