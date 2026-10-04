# CBS — bornes calculées pour des nœuds encore en file

4 octobre 2026, référence `7124e667`, Linux x86_64 / Clang 22 Release, CPU.
Les bornes déjà calculées de nœuds jamais retirés représentent **16,73 % /
22,79 %** du quota sur les deux originaux à 24. Ce diagnostic justifie un
essai d’évaluation différée ; ce n’est ni une économie garantie ni un verdict
temporel. Aucun algorithme natif n’est modifié ou intégré dans ce lot.

| Scène originale | Nœuds en file | Charges de leurs bornes | Part de tous les contrôles |
| --- | --- | --- | --- |
| 12 · aller | 359 | 155 450 | 21,60 % |
| 12 · retour | 23 | 43 342 | 25,74 % |
| 24 · aller | 122 | 167 347 | 16,73 % |
| 24 · retour | 56 | 227 937 | 22,79 % |

Les deux originaux à 12 arrivent ; les deux 24 restent `budgetExceeded`,
au million de contrôles et 360/201 états admis. Les fenêtres, quatre routes,
4 096 nœuds et 64 MiB ne changent pas. Toutes les métriques non temporelles
des quatre rapports sont exactement celles de la référence : routes, coûts,
arrivées, préparation, mémoire de recherche, admissions et charges.
`physics=not_simulated` reste distinct d’une certification des contacts hôte.

## Contrat d’attribution et trois catégories

1. **Replays originaux : 4/4 exacts.** L’admission incrémente le compteur
   diagnostique après la même charge native ; aucun calcul n’est évité.
   Les sites couvrent exactement le compteur natif, même au refus de quota.
2. **Ledger indépendant : six cas.** Charges à trois échelles, ordre inverse,
   adresse réutilisée après rejet puis dans un autre domaine, doublon terminé,
   exception avant complétion. Les sommes et catégories attendues sont fournies
   indépendamment du compteur ; le scope RAII conserve les charges interrompues.
3. **Intégrité : sources et binaires courants inchangés.** SHA de bibliothèque,
   Studio, sources originales et helper testé ; règles et workloads conservés.
   Le checkout WSL reste `c738208c` avec sources synchronisées, configuration
   enregistrée ; ce n’est pas une autre branche de fonctionnalité.

Une identité comporte le domaine et l’adresse empruntée. Chaque tentative de
borne a un slot de valeur propre ; les nœuds admis sont retenus par la frontière
jusqu’à sa destruction. Un slot de rejet n’est donc pas confondu avec une adresse
réemployée. Le destructeur enregistre les charges, puis admission/retrait marquent
les slots. Les bornes complètes non admises, les calculs interrompus et les nœuds
jamais retirés sont disjoints. Le budget qui interrompt une borne ne certifie pas
son résultat. Aucune dépendance à une scène ou à un nombre d’agents.

Les maps/vectors diagnostiques sont **hors PMR**, sans promesse de thread safety
ou de mesure de mémoire/vitesse. Ils concernent les previews isolés du runner.
Les quatre replays prouvent leur absence d’effet sur les métriques exercées,
pas une instrumentation universelle. Le premier générateur arrêté sur un compte
incorrect de sites est conservé ; corrigé avant toute compilation du diagnostic.

![Attribution des bornes](charges.png)

Bleu : bornes des nœuds retirés ; orange : nœuds restés en file ; violet :
bornes écartées/interrompues ; gris : autres contrôles. Les quatre colonnes
partagent la même échelle ; chaque contrôle figure dans une catégorie.

L’essai suivant reste isolé : borne peu coûteuse à l’admission, raffinement
avant expansion/résultat et réinsertion si nécessaire, sous contrats explicites.
Priorités immuables dans la file, identités canoniques inchangées, mémoire et
réinsertions sous quotas. Toute nouvelle défaillance au quota froid de 251 ou
aux ressources originales rejette le candidat. Voir la
[publication IJCAI, §6](https://www.ijcai.org/proceedings/2019/0063.pdf) et
[l’adaptation proposée à RGN](../../../../docs/cbs_scalability.md).
Les propriétés de MAPF sur grille ne prouvent pas les contrats physiques de RGN.

Les scopes et 21 benchmarks du [lot précédent](../cbs-chronological-contact-20261004/README.md)
ne sont pas relancés ni présentés comme une qualification globale de ce diagnostic.
PLAN-001 et ARCH-001 restent ouverts, aucun 24 résolu et aucun gain CPU annoncé.

[Mesures](measurements.json), [résumé](summary.json), [manifest](manifest.json),
[preuves et producteurs](evidence.zip). 55 entrées,
591958 octets, SHA-256
`7d7e09e59805d2f187e5c44f3fee46ce3c55da39e475a249bb9be4d7a16b66fa`. Sources, configuration, commandes et refus
retenus ; bibliothèques et exécutables lourds exclus.
