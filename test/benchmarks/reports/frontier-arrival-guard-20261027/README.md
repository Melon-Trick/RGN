# Garde des arrivées recentrées — 27 octobre 2026

Après `acfe04b3`, seules les assertions du contrat `discrete-frontier` sont
renforcées. Les six parcours `brakingPrefix` recentrés qui arrivaient doivent
continuer à arriver : un maintien nouveau ne peut plus y être accepté au titre
d'un simple refus borné. Les cas aux coordonnées originales gardent leur limite
explicite ; une amélioration en arrivée y reste autorisée.

**Un seul CTest par OS**, via `tools/test/development.py --scope discrete-frontier`.
Il conserve 96 préparations, deux rollbacks et 24 variantes physiques : 18 arrivées
et six maintiens préexistants observés. Aucune reprise de benchmark, Studio,
Java, Memcheck ou des autres composants. Le noyau de production et les deux SDK
sont identiques à ceux du [correctif qualifié](../retained-approach-frontier-20261027/README.md).
Les autres preuves et limites de ce lot restent datées ; 125/222 cases cochées,
97 ouvertes et 11 tickets globaux ouverts.

`evidence.zip` conserve sources avant/après, commandes et rapports ciblés.
Vérification sans recompilation :

```sh
python test/benchmarks/reports/frontier-arrival-guard-20261027/verify.py --check-source
python test/benchmarks/reports/retained-approach-frontier-20261027/verify.py
```

La vérification des sources de l'ancien rapport s'applique à son commit figé,
`acfe04b3`, et non à ce garde plus strict. Prochaine action fonctionnelle inchangée :
réduire le préfixe de freinage à grandes coordonnées, sans masquer un maintien
ni modifier les paramètres choisis par l'utilisateur.
