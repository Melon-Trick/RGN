# Propriétaire du candidat ControllerIntent — ARCH-001

Correctif distinct de la [relocalisation Engine](../engine-module-layout-20261030/README.md),
sur `c9d2820c`. Ce lot ferme seulement le constat du garde motion hérité.

`ControllerIntent` est une valeur privée commune au noyau de pas physique :
candidat géométrique/directionnel, sans publication, ressources retenues ni
autorité d'exécution. Son en-tête existait avant le déplacement ; son propriétaire
commun est maintenant déclaré explicitement dans le garde, à côté de ses accès
et de la transaction de pas. Aucune règle générique d'exception n'est ajoutée.
Les fonctionnalités restent dans leurs sous-packages ; aucune source C++/Java,
ABI, configuration ou stratégie de navigation ne change.

| Validation ciblée | Résultat conservé |
| --- | --- |
| Régression avant correction |Le nouveau test échoue seul parmi huit : le candidat commun est refusé comme fonctionnalité à plat. Le refus réel du parent est aussi conservé dans le rapport Engine. |
| Frontières après correction |Huit tests par OS passent : valeur commune admise, fonctionnalité à plat refusée, import réservation→CBS, import CBS→consommateur, imports transitifs des stratégies/kernel et cycle toujours refusés. |
| Consommateur réel |Le seul CTest `rgn.motion-control-packages` passe par OS et vérifie235 en-têtes privés. Scope explicite `motion-package-ownership` ; les autres douze CTests du déplacement ne sont pas répétés. |
| Sélection et build |Neuf tests de scopes par OS passent. Le runner vérifie les dépendances SDK ; Ninja ne recompile rien sur les deux OS. Le temps de vérification des globs WSL n'est pas un gain de performance. |

La responsabilité du garde reste l'ownership et le graphe lexical d'imports,
sans comportement de navigation ni autorité globale. La composition par les cinq
contrats et les événements des propriétaires restent inchangés ; le contrat de
valeur ne nécessite pas une hiérarchie virtuelle. Les sept autres frontières
de régression restent en place. Ce passage ne qualifie pas l'algorithme CBS ou
une conformité architecturale globale.

`evidence.tar.xz` conserve l'échec original, les deux passages ciblés, leurs
JUnit/logs, les sources qualifiées et empreintes. Les rapports WSL achevés sont
copiés avec comparaison SHA256 et le scratch retiré. `storage.json` décrit le
retrait du propriétaire temporaire, après vérification de l'archive.

```powershell
python -B test/benchmarks/reports/motion-package-owner-20261030/verify.py --check-source
```

La migration Engine et cette correction couvrent donc les treize contrôles
sélectionnés sur les deux OS, en deux lots. Remaining128/222,11 tickets actifs.
Suite : Studio, dans son propre commit ; dettes physiques et rétention Maven ouvertes.
