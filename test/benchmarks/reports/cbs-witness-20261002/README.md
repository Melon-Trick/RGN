# Témoins géométriques CBS — 2 octobre 2026

Le prédicat de collision du domaine relatif commence par le rejet spatial
conservatif existant. Lorsque les cordes des deux trajectoires suggèrent un contact,
il localise les **vrais segments** à cet instant et appelle le même oracle continu.
Une approximation manquée revient au parcours complet et à son cache absolu.
La corde ne certifie jamais, à elle seule, un contact ni une absence de contact.

Le témoin peut être postérieur au premier contact. Seul le prédicat d’existence
l’utilise ; les requêtes de premier contact gardent leur parcours exact.
`CbsSearchContext::withConflict` compose le prédicat, la table relative garde
les identités/écarts, et `LinearSeparation` partage le calcul double précision
avec l’oracle existant. Aucun algorithme copié dans les bindings, ni nouveau
réglage public ou hypothèse propre à Ground/Volume.

## Vérification et mesures

Windows ARM64 Release, mêmes budgets, scènes et seuils.

- 16/16 CBS/Recast ; 34/34 coordination, Java FFM/Spotless/Javadoc ; trois suites
  Studio, 76/76 arrivées ; 21/21 benchmarks historiques.
- Les sondes sont comparées aux collisions balayées exhaustives, sur les mêmes
  variations temporelles, géométriques et d’échelle que l’index. Contre-exemples
  explicites : corde libre mais vraie collision ; cordes croisées mais vrai détour libre.
- Croisement de 512 segments : **33 → 20** unités de travail. Le témoin et le
  premier contact sont volontairement distincts ; leur existence est identique.
- Croisement Studio : **20 545 → 15 410 expansions**, mêmes trajectoires/choix,
  mémoire de recherche inchangée à 1 252 136 octets.
- Huit alternances contrôlées : **1 087,92 → 1 099,70 ms**, contrôle de référence
  1 098,08 ms. Le garde inchangé passe ; aucun gain de temps global revendiqué.
- Compromis conservé : Undulating 16 aller **5 605 347 → 5 702 070** expansions
  (+1,7 %), retour **1 518 980 → 1 543 244** (+1,6 %). Les mêmes 1 420/67 nœuds
  sont admis ; huit CSV physiques Recast restent strictement identiques.
- Clang-tidy sans diagnostic du projet. Aucun nouveau candidat de duplication
  substantielle en production ; un candidat normalisé entre deux `main` de tests
  est relu comme structure de lancement, avec des suites différentes. Les 213
  fichiers aux limites de parsing préexistantes ne sont pas déclarés corrigés.

La première sonde oubliait de préserver le rejet spatial avant la recherche
positive : le catalogue historique 128 dépassait quatre millions d’expansions.
Ce contre-test est conservé ; le rejet spatial commun est rétabli, sans relever
le quota ni supprimer le test. Le repli utilise aussi le cache absolu initial.

## Refus conservés

| Catalogue Volume | Routes préparées | Admissions | Verdict |
| --- | ---: | ---: | --- |
| 12 aller | 48 | 784 | Plafond de 1 000 000 expansions |
| 12 retour, nouveau | 48 | 815 | Même plafond |
| 24 aller | 96 | 42 | Même plafond |
| 24 retour, nouveau | 96 | 11 | Même plafond |

Aucun de ces quatre résultats n’est compté comme réussite. Les neuf blocages
Ground restent ouverts, de même que les autres critères des quatre lots PLAN-001.
Suite : qualifier la faisabilité du catalogue et certifier des intervalles de
départ, au lieu de vérifier séparément chaque décalage entre deux routes.

## Piste écartée

La propagation de la borne du parent a été essayée dans la recherche commune.
Les 16 tests passent, mais les charges connues ne s’améliorent pas et les refus
persistent. L’essai est retiré du code livré ; son source et ses rapports restent
archivés. Il s’appuie sur le principe Pathmax décrit par
[Felner et al., section 5](https://webdocs.cs.ualberta.ca/~holte/Publications/aij2011-InconsistentHeuristics.pdf),
sans prétendre que cette propriété suffise à résoudre ces catalogues.

Rejeu : profils `cbs-bounds`, `cbs-scale`, `coordination`, `formation-routing` de
`tools/test/development.py`. Le manifeste couvre l’archive compacte, y compris
les résultats refusés, replays supplémentaires et comparatif contrôlé. Les traces
physiques du croisement sont inchangées : [image conservée](../cbs-spatial-20261002/proof.png).
