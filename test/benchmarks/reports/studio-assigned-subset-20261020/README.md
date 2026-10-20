# Admission de la guidance — 20 octobre 2026

Un agent peut être bloqué à l’intérieur de sa grande région d’arrivée tout en
restant hors de la place qui lui a été attribuée. La guidance comparait son état
à la première région et ne tentait alors aucune préparation. Elle vérifie
désormais la sous-région assignée, avec les mêmes précision, cible et observation.
Le rayon zéro représente le point observé ; aucun réglage utilisateur n’est changé.

## Quatre catégories et limites

1. **Reproduction.** La régression échoue avec l’ancien prédicat puis passe avec
   le nouveau. Douze variantes combinent trois échelles, deux poses et deux ordres.
   Elles conservent position, sous-région, précision et absence d’arrivée fabriquée.
2. **Anciens contrats.** Quatre contrats passent sur Windows et quatre sur Linux.
   La correction est construite séparément du raccordement
   optionnel de préparation Studio. Le contrat historique de guidance garde ses
   variantes et refus ; le SDK natif, l’ABI et Java ne sont pas modifiés.
3. **Corpus externe.** Les contrats Ground, replan et généralité du support
   restent exécutés avec la correction isolée. Les reçus indiquent exactement
   les tests et plateformes ; ce n’est pas une qualification globale de Studio.
4. **Grands replays diagnostiques.** Six observations de 3 600 pas conservent
   26/15/21 événements d’arrivée et passent leur audit physique. Elles proviennent
   du candidat Studio avec la nouvelle permission de modes absente, distinct
   de la construction isolée. Elles ne montrent aucun gain d’arrivée collective.
   Une comparaison complémentaire des états terminaux est conservée : la référence
   binaire Linux actuelle et le candidat sont comparés séparément de l’ancien
   diagnostic historique. Ce dernier donne 56 états au repos sur le cas inversé,
   alors que le binaire de référence courant en donne déjà 52 ; cet écart ne doit
   pas être attribué sans preuve au prédicat modifié. Le candidat isolé conserve
   les 52 états au repos, les 15 arrivées et toutes les traînées natives, bit à bit,
   face à cette référence Linux actuelle.

![Traînées et événements natifs](assigned-subset.png)

Les points bleus ont un événement d’arrivée ; les croix orange n’en ont pas.
Les axes ont la même échelle. Un état au repos ne constitue pas, à lui seul,
une arrivée. Le statut 4 signale le refus de budget et le statut 0 un succès de
préparation ; aucun des deux ne garantit que toute la foule termine.

Les entrées, sorties, refus et recettes sont conservés dans `evidence.zip` avec
leurs empreintes dans `qualification.json`. `verify.py` contrôle les octets,
les reçus et les limites enregistrées. Les neuf grands refus Ground restent
ouverts, comme PLAN-001/ARCH-001 ; aucune case supplémentaire n’est cochée.
Les benchmarks CPU, le pic RSS et la GUI interactive ne sont pas requalifiés.

```text
python test/benchmarks/reports/studio-assigned-subset-20261020/verify.py
```
