# CBS : plafond de premier contact certifié, essai rejeté

PLAN-001 / ARCH-001, **11 octobre 2026**, production `4c246ff3`, suivi `0f7c77ec`.
Le prototype ne résout pas le grand exact et augmente le travail des trois
bornés. Aucun comportement de production intégré, caps inchangés.

## Quatre catégories

1. **Contrat et géométrie.** Une stratégie statique de premier contact utilise
   les propositions de témoin existantes, certifiées par les vraies feuilles.
   Un contact réel fournit un plafond inclusif ; un temps seulement proposé
   ne restreint rien. Index, phases et kernel continu partagés. Cache injecté
   seulement sur les calculs manquants, aucun changement des clés. Comparaison
   indépendante de premier contact par énumération des segments sur 9 216
   modèles, huit frontières, 24 courbes et faux contact. Un témoin postérieur
   ne remplace pas le premier contact. L'oracle partage le kernel géométrique.
2. **Contrôle et mémoire.** GCC13 strict, Clang22 ASan/UBSan/NDEBUG/leaks de
   fixture passent : 27 préfixes du témoin et 35 du raffinement interrompus,
   aucune allocation de requête, scratch libéré, deux politiques possédées.
   Le premier test de frontière exigeait à tort un probe vide : il certifie
   correctement un contact ultérieur (5,87868), égal à l'oracle et au résultat.
   Refus et diagnostic conservés ; le test vérifie désormais qu'une proposition
   de chord antérieure au vrai contact ne coupe pas ce résultat. Le refus GCC
   initial de construction implicite du plafond est conservé ; valeur explicite
   corrigée sans détendre les diagnostics. Pas de qualification cognitive/native
   Clang stricte ou globale d'architecture.
3. **Consommateurs.** Quatre rapports complets Windows x86_64 GCC13 Release,
   CPU, 1M contrôles/4096 nœuds/64MiB, 1800 pas/120 s. Les trois bornés gardent
   tous leurs champs fonctionnels hors travail/conflits et durées : 48 arrivées,
   audit cinématique et corps balayés passant. Exact : quota, zéro arrivée.
   `physics=not_simulated`, sortie3 volontaire sur succès du runner. Aucun
   nouveau rejeu des sept autres exacts, Recast/C/Java/GUI ou physique hôte.
4. **Coût et isolation.** Seul l'objet CBS diffère sur 384 membres d'archive ;
   la production reste byte-identique. Les hints additionnels ne rentabilisent
   pas leur coût dans ces rapports. Pas de verdict CPU/RSS. Producteurs et
   preuves ZIP vérifiés par CRC et SHA de chaque entrée, figure native inspectée.

| Cas | Travail livré | Travail essai | États livré / essai | Arrivées |
| --- | ---: | ---: | ---: | ---: |
| Exact24 aller | 1000000 | 1000000 | 607 / 590 | 0 |
| Borné1,25 ·24 aller | 637713 | 654779 | 226 / 226 | 24 |
| Borné1,25 ·12 aller | 146691 | 154058 | 67 / 67 | 12 |
| Borné1,25 ·12 retour | 154861 | 160875 | 69 / 69 | 12 |

![Travail et arrivées](work.png)

Bleu : arrivée vérifiée ; rouge : refus au quota, échelle commune. Les variations
de PMR de l'exact à moins d'états n'établissent pas un progrès de mémoire.
La présence d'un témoin réel ne garantit pas que sa recherche soit rentable.

Prochaine action : mesurer le choix du participant à partitionner parmi une
paire conflictuelle, en utilisant les domaines de routes déjà retenus. Garder
les partitions disjointes et exhaustives, les preuves, objectifs et budgets
communs ; aucun oracle supplémentaire gratuit ni branche par identité de scène.
Cette piste n'est pas qualifiée. PLAN-001 / ARCH-001 restent ouverts.

[Mesures](measurements.json), [différences](comparison.json), [reçu](receipt.json),
[preuves](evidence.zip), [producteurs](producers.zip), [SHA](manifest.json).
Les producteurs privés nécessitent les références et arbres Windows datés.
