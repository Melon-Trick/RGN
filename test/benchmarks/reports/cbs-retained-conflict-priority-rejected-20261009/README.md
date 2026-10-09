# Priorité de conflit par minima de paire retenus : rejet

Essai privé Windows GCC13 Release sur `4af50207`, EES1,25 ;mêmes quatre retours
Volume24, caps1000000 contrôles/4096 admissions/64MiB. Aucune intégration.

Le domaine relatif exposait une lecture synchrone des minima complets déjà
retenus pour les masques/départs du nœud, avec le port existant et ses charges.
Un contexte emprunté servait seulement l'évaluation du nœud avant enqueue.
Priorité lexicographique :gain positif de paire, puis somme des arrivées.
Lecture absente/incomplète/noPath non consommable :gain inconnu traité comme
zéro pour ce guidage, jamais comme certificat de clearance ou faisabilité.
Aucun nouveau solve, nouvelle allocation PMR, champ Node, clé mutée ou branche
liée à une scène. Ce n'est pas une classification complète cardinal/semi/non.

| Retour | Admissions actuelles | Admissions essai | Résultat essai |
| --- | ---: | ---: | --- |
| Standard | 240 | 151 | Quota |
| Gabarits | 66 | 311 | Quota, régression |
| Ordre | 224 | 205 | Quota |
| Repère | 230 | 171 | Quota |

Le retour gabarits passe actuellement en458120 contrôles et24 arrivées ;l'essai
épuise le million et ne publie aucune route. Les trois autres refus ne sont
pas résolus. Moins d'admissions sur certains cas n'établit aucun progrès.

Trois catégories de contrôles négatifs :

- Quatre replays historiques :originaux/configuration/caps inchangés,
  comparaison des métriques conservée dans `comparison.json`. Zéro arrivée,
  une régression supplémentaire, quatre refus sûrs au quota.
- Publication et ressources :sorties vides, bodies stationnaires sûrs,
  admissions et PMR sous leurs caps ;aucune qualification de mouvement réussi.
- Isolation :un objet sur384 modifié dans l'archive privée ;hashes de la source,
  de l'archive et du runner main conservés. Snapshots et producteurs retenus,
  aucun header de cet essai compilé dans le produit. Pas de suite globale ou
  de sanitizer de ce candidat :il est rejeté avant promotion.

`campaign-receipt.json` reste négatif. `receipt.json` décrit la régression,
pas un pass de comportement. Le [profil des phases](../cbs-ees-phase-profile-20261009/README.md)
reste une observation conservant les métriques actuelles, distincte de ce probe.

Référence relue :[EECBS, §2.2 et §4](https://jiaoyangli.me/files/2021-AAAI-1.pdf).
La dépendance relaxée entre alternatives ne remplace pas l'analyse des deux
partitions effectivement choisies. Les caches sont incomplets et les contraintes
relatives n'ont pas toutes été incluses dans ces minima retenus. Ce rejet ne
prouve pas que la priorisation des conflits serait inutile ;il interdit de
promouvoir cette adaptation. Suite :comparer la progression des bornes et coûts
sur les partitions réelles, sans doublonner les oracles ou augmenter les quotas.
