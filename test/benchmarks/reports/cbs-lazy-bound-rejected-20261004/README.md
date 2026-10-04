# CBS — évaluation différée rejetée au quota

4 octobre 2026, référence `feae7b28`, Linux x86_64, Clang 22 Release / CPU.
Le candidat isolé diminue les contrôles des deux originaux Studio à 12 mais
**introduit 24 refus sur 48 catalogues physiques au quota de nœuds inchangé**.
Il augmente aussi la mémoire des quatre originaux. Aucune modification de
l’algorithme de production n’est intégrée ; la régression utile est conservée.

## Cinq catégories

1. **Contrat abstrait : 36 cas par stratégie.** Trois échelles, deux ordres,
   branche impossible présente/absente et plafonds de 2/3/4 nœuds. La référence
   réussit 30 cas ; le candidat 24, avec six nouveaux refus. Une stratégie
   immédiate substituée derrière le même port reproduit les 36 résultats initiaux.
2. **Catalogues physiques : 48 cas.** Trois échelles, rotation/translation,
   ordre inversé, deux rayons et plafonds 2/3. La référence réussit 48/48 avec
   deux admissions ; le candidat refuse les 24 cas au plafond 2. Les 24 autres
   réussissent avec trois admissions et davantage de mémoire. Coût optimal 6,
   routes, absence de publication et libération du ledger contrôlés.
3. **Stratégie : huit cas.** Borne absente, 0/1/2, négative, NaN, infinie et
   annulation. Priorités et nœuds immuables, pas de double raffinement, charges
   et libération conservées. Ces passes ne compensent pas les refus précédents.
4. **Quatre replays Studio originaux.** Les 12 gardent routes/coûts/arrivées :
   719 643 → 686 128 contrôles à l’aller, 168 400 → 161 030 au retour.
   Les 24 restent au million : admissions 360 → 381 et 201 → 224.
   Les quatre hausses de `search_bytes` échouent au garde historique inchangé.
5. **Régression permanente et anciens contrats.** Le scope CBS courant passe
   11/11 avec les 48 quotas ajoutés ; le même test relinké sur le candidat
   échoue sur le quota. Les huit lignes de métriques catalogue historiques
   restent identiques. Lint strict propre sur l’unité modifiée.

| Original Studio | Mémoire de recherche actuelle | Candidat rejeté |
| --- | ---: | ---: |
| 12 aller | 3 751 936 | 3 760 128 |
| 12 retour | 2 988 384 | 2 988 896 |
| 24 aller | 5 986 592 | 6 003 728 |
| 24 retour | 5 690 936 | 5 718 584 |

Octets PMR mesurés ; aucune mesure temporelle ni promesse de gain CPU.
Les nouveaux snapshots de file occupent 32 octets au lieu de 16.
Les budgets, métriques, workloads et seuils restent inchangés.
`physics=not_simulated` ne certifie pas les contacts d’un hôte externe.

![Comparaison des contrôles](comparison.png)

Bleu : arrivée vérifiée ; rouge : refus au quota. Échelle commune ; « Essai »
désigne exclusivement le candidat rejeté, absent de la production.

## Cause et architecture

La borne exacte détectait une branche impossible avant son admission. La
différer permet à cette branche de consommer un crédit de nœud avant son
rejet, privant sa sœur faisable de ce crédit. Augmenter le quota ou dispenser
ces états de charge masquerait la régression ; ces contournements sont exclus.

Le prototype distingue contrat d’estimation/initialisation, stratégie différée,
comparateur partagé et orchestration. L’initialisation retourne un booléen afin
que la stratégie immédiate substituable puisse refuser avant admission.
Les entrées de file possèdent un nœud const et une priorité immuable ; un
raffinement crée une nouvelle entrée. Aucun callback emprunté ne s’échappe.
La première version du port et le générateur arrêté sont conservés.

Prochaine action : examiner l’élimination de routes sans support à partir de
certificats complets `noPath` déjà calculés, avant admission. Un résultat absent,
incomplet ou interrompu ne suffit jamais. La
[cohérence d’arcs, §4.3](https://artint.info/3e/html/ArtInt3e.Ch4.S3.html)
décrit l’élimination de valeurs sans support dans un autre domaine ; son
adaptation aux fenêtres, corps et délais de RGN reste à prouver. Ce mécanisme
ne certifie pas à lui seul une solution globale. Garder les masques complets,
budgets communs, quota froid 251 et contre-exemples retenus.

PLAN-001 et ARCH-001 restent ouverts ; aucun 24 résolu. Les campagnes Java,
Recast et 21 benchmarks du lot de production précédent ne sont pas répétées
pour ce lot de tests et ne constituent pas une qualification globale actuelle.

[Résumé](summary.json), [manifest](manifest.json), [preuves](evidence.zip).
93 entrées, 640086 octets ; SHA-256
`9255c1eec021bb3124fc8cd79f51f298f16b216c646af8e22e1317a066609858`. Producteurs, sources, commandes, configuration
et échecs conservés ; exécutables et bibliothèques lourds exclus.
