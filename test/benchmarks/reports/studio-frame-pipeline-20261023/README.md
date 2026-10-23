# Composition des phases Runner — 23 octobre 2026

ARCH-001, référence `78c31048`, ABI1.138. `stepFrame` compose trois phases privées
dans le Runner existant : complétion du ticket, préparation ordinaire et mise à
jour des récupérations. `FrameReadiness` rapporte pending/ready/refused pour cet
appel synchrone ; ce fait local ne constitue ni nouvelle stratégie sélectionnable,
ni commande de retry ou renouvellement de grant. Les ports interchangeables
`IAvoidanceRuntime`, `IRestedArrivalRetarget` et la continuation réservée restent
les frontières de comportement. Aucun moteur, bus, propriétaire concurrent,
membre de données, configuration ou mode supplémentaire.

Les branches réservée/worker/formation précèdent toujours la frame ordinaire.
Les deux récupérations relisent leurs phases dans l'ordre initial après callbacks.
`FramePublication` capture/suspend/reprend les métadonnées, puis le propriétaire
physique existant publie. Exception et invalidation remontent au même `step` ;
l'ancienne autorité n'est pas remplacée par une simple proposition ou attente.
Les helpers remplacent leurs anciens blocs, sans chemin de compatibilité dupliqué.

Cinq catégories :

- **Contrat et ordre.**2863 tokens conservés : wrapper/exception/invalidation,
  frame complète après expansion des seules phases extraites, header hors
  déclarations privées ajoutées. Aucun champ de données ajouté. Le contexte
  local est O(1) temps/stockage, hors tous les calculs, callbacks, allocations et
  destructions délégués. Aucune optimisation ou baisse de coût CPU annoncée.
- **Cycle de vie asynchrone.**Les contrats existants rejouent Ground et Volume,
  deux sens et mondes édités, sous destination et stopping : huit parcours par
  politique, comparaison synchrone/asynchrone à chaque frame. Attente, échéance
  expirée, reset, annulation, édition périmée et destruction conservent le ticket,
  les pins et l'absence de publication prématurée. Les preuves antérieures du
  [fitting](../trajectory-fitting-owners-20261022/README.md) couvrent le même
  corps Runner de référence ; elles ne sont pas recomptées comme nouvelle campagne.
- **Consommateurs physiques.**43/43 contrats Windows,42/42 Linux et desktop
  Windows passent via `development.py`, sous leurs limites originales. Frames,
  réservations, actions, freinage initial, récupération au repos/stationnaire,
  formations, tiers mobiles, corpus Recast et refus restent couverts. Le contrat
  supplémentaire Windows exerce les vraies commandes ImGui de cohorte ; Linux
  reste headless. Cela ne constitue pas une session GUI interactive.
- **Rejeux conservés.**41 JSON avant/après par OS, tous concordants hors des neuf
  champs CPU du contrat natif de comparaison ; deux fichiers sont entièrement
  identiques par OS. Un second reçu conserve chaque octet hors des seules
  valeurs CPU, y compris signe du zéro et représentation numérique. Géométrie,
  états, temps simulé, ressources, refus et événements restent comparés. Les164
  JSON complets sont conservés sans perte dans `journeys.tar.xz` de l'archive.
- **Revue et parité.**Clang22, tidy strict et garde cognitif25 passent pour le
  candidat ; le refus29 de l'ancien `stepFrame` est retenu. Aucun seuil ou
  suppression nouveau. SDK natif/C/Java et configuration n'ont pas changé depuis
  `6bf2cd0b` et sa qualification50/50+FFM/publication par OS ; pas de deuxième
  compilation Java indépendante. Les anciens diagnostics globaux de padding,
  initialisation et autres kernels restent suivis sous LINT-002/ARCH-001.
  Aucune qualification Memcheck du Runner/Jolt complet ni borne mémoire globale
  n'est revendiquée par cette extraction sans nouveau buffer.

![Parcours natifs après migration](runner.png)

Quatre arrivées Ground et quatre Volume, issus des rapports natifs Windows après
migration ; chaque couleur désigne un agent. Ronds=départs, étoiles=places
attribuées, lignes=positions observées, gris=géométrie. Axes en mètres, aspect
spatial conservé ; vitesses calculées depuis les observations et le pas natif.
Image inspectée, rendue par l'outil existant ; Python ne simule aucun mouvement.
Les temps affichés appartiennent à ces exécutions, sans comparaison de performance.

`python verify.py --current` contrôle sources, reçus et sorties conservées sans
rebuild. La [revue finale](../architecture-migration-20261023/README.md) réconcilie
les propriétaires identifiés. ARCH-001/PLAN-001 restent ouverts pour leurs dettes
globales/fonctionnelles ; neuf grands Ground et huit optimums exacts CBS ne sont
pas déclarés résolus. Aucun comportement nouveau livré et objectif général suspendu.
