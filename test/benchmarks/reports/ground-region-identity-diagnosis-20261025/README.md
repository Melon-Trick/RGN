# Diagnostic des identités de régions Ground

Sur `ef55720e`, six sondes privées reproduisent un défaut du domaine d'encodage
watershed, sous ARCH-001/LINT-002. **Ce rapport est rouge ; aucun correctif de
production ni qualification globale n'est livré par ce diagnostic.**

La fixture crée de vraies fenêtres de 3×3 cellules marchables, séparées par une
cellule vide. Elle passe par la compaction native, le calcul natif du champ de
distance, puis la partition demandée. Le maximum de distance calculé vaut 2 ;
aucun champ de distance synthétique ne force le chemin watershed.

| Régions demandées | Partition | Retour | Identités distinctes | Cellules faussement marquées bordure |
| --- | --- | --- | --- | --- |
| 4 | watershed | succès | 4 | 0 |
| 32 767 | watershed | succès | 32 767 | 0 |
| 32 768 | watershed | succès | 32 768 | 9 |
| 33 000 | watershed | succès | 33 000 | 2 097 |
| 33 000 | monotone | refus | 0 | 0 |
| 33 000 | layers | refus | 0 | 0 |

Les trois partitions réservent le bit haut de l'identifiant 16 bits aux bordures.
Monotone/layers contrôlent déjà ce domaine avant admission d'une nouvelle région.
Watershed contrôle seulement `0xffff`, après un remplissage réussi ; les valeurs
avec le bit de bordure peuvent donc atteindre le filtre et les spans publiés
par cette fonction privée. Son `maxRegions` reste 32 767 malgré les 33 000
identités observées. Les deux refus témoins conservent `maxRegions=0` et tous
les identifiants de spans à zéro.

Prochaine action : expliciter cette frontière commune dans le propriétaire
privé des régions, conserver les résultats représentables et refuser un
candidat non encodable avant sa publication. Ne pas relever de réglage,
élargir le type public ou ajouter de fallback. Étendre les régressions autour
de la frontière, les variations de géométrie et d'ordre, puis qualifier les
consommateurs publics/FFM, mémoire, corpus et benchmarks avant intégration.

Les sorties ne qualifient pas le provider public complet, les contours,
le maillage final ou une route physique. Leurs durées ne sont pas des mesures
de performance contrôlées. Un seul petit client lie le SDK existant ; aucune
copie du SDK ni nouvel arbre de build. Sources, commandes, hashes et six sorties
originales sont conservés dans l'[archive](evidence.zip), publiée par
`tools/editor/campaign/evidence.py` après vérification de ses onze fichiers.

```text
python test/benchmarks/reports/ground-region-identity-diagnosis-20261025/verify.py
```

[Périmètre et empreintes](summary.json). Aucun ticket ni case clos :
**120 validés / 102 ouverts**.
