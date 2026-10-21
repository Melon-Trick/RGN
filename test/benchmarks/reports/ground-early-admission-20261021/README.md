# Admission collective avant le blocage

Diagnostic PLAN-001 / ARCH-001 sur les scènes Ground historiques originales,
sans modification des algorithmes, corps, marges, plafonds ou commandes hôtes.
Il corrige la prochaine action : armer une demande puis attendre le premier repos
ne suffit pas à préserver les conditions de la préparation collective.

| Variante de 64 corps | Premier contact des enveloppes | Premier blocage | Contacts au blocage | Pas de freinage / plafond |
| --- | ---: | ---: | ---: | ---: |
| Aller | 272 | 445 | 74 | 911 / 16 384 |
| Retour | 272 | 447 | 76 | 905 / 16 384 |
| Ordre permuté 19 | 272 | 445 | 82 | 841 / 16 384 |

Les contacts ci-dessus portent sur les sphères de réservation avec la marge
demandée de `0.05000000074505806`. Aucun contact des sphères physiques n'est
observé dans ces captures. Ce diagnostic ne requalifie pas toute la trajectoire
physique ni un moteur hôte externe.

![Déclenchement et travail de freinage](early-admission.png)

À gauche, point rouge : premier contact des enveloppes ; carré bleu : premier
blocage. À droite, barres : prévisions de freinage individuelles cumulées ;
pointillé rouge : plafond demandé. Les axes sont communs aux trois variantes.

## Trois catégories de vérification

1. **Géométrie et déclenchement.** Le prédicat natif continu, utilisé ici sur
   des positions constantes dans un intervalle normalisé, constate le premier
   contact avant tout signal de blocage. Ce n'est pas une occupation stationnaire
   promise pour des corps mobiles. Un recomptage rationnel exact des valeurs
   binary32 enregistrées retrouve les contacts des trois captures.
2. **Freinage et certificat.** Chaque corps mobile est prédit par
   `prepareMovementController`, avec son mode courant, sa véritable observation,
   le pas physique existant et un plafond commun décrémenté. Les prévisions
   réussissent dans les 2 Mio explicitement disponibles au diagnostic. Les corps
   déjà au repos restent fixes. `NavigationReservations::reserveAll` refuse
   ensuite l'ensemble avec `conflict` à `t=0`, origine relative de cette prévision
   depuis l'état courant au blocage, sous les rayons/marges inchangés.
   Ce succès individuel n'accorde aucune autorité collective ni budget de routage.
3. **Immutabilité et filiation.** États physiques complets avant/après les
   prévisions identiques octet pour octet, deux exécutions reproduisant tous les
   faits des rapports hors neuf champs CPU nommés. Aller/retour reproduisent aussi
   les rapports du diagnostic de repos précédent, après comparaison explicite des
   six champs de permission collective alors activés ; aucun autre fait écarté.
   L'ordre permuté n'a pas cette comparaison historique supplémentaire.

Sources du pilote, commandes de compilation/édition de liens, scènes originales,
rapports, captures et contrôle exact sont conservés dans `evidence.zip`.
`python -X utf8 test/benchmarks/reports/ground-early-admission-20261021/verify.py --current`
vérifie les pièces et l'absence de modification des sources de comportement
depuis la référence. Le PNG a été inspecté.

## Conséquence et limites

Composer une admission collective anticipée, avec certificat de la transition
physique et des marges demandées, avant que le pipeline ordinaire perde cette
séparation. Réutiliser les ports de préparation, certification, publication et
exécution existants ; conserver les quotas, échéances, refus et propriétaires.
Le seul signal `stalled` arrive trop tard sur ces trois replays. Cela ne prouve
ni qu'une admission plus tôt résoudrait le routage complet, ni que les budgets
cumulatifs suffiraient à toutes les routes. Aucun fallback, agrandissement de
plafond ou réduction de marge n'est introduit.

**Aucun des neuf grands refus Ground n'est clos. Aucun nouveau comportement
de récupération n'est livré par ce rapport.** CBS borné reste dans son périmètre
accepté ; PLAN-001 et ARCH-001 restent ouverts.
