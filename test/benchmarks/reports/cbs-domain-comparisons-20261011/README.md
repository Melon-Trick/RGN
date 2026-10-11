# CBS : comparaison des domaines et des coupures

**11 octobre 2026 · PLAN-001 / ARCH-001 · référence `454c3d2b`.**
Windows, GCC13 Release, CPU, ABI1.124. Aucun changement du moteur livré,
aucun essai activé, aucun ticket clos. Les huit grands exacts restent ouverts.

## Résultat

Huit compositions privées réutilisent le moteur, les services physiques,
l'objectif et les plafonds existants. Les **58 comparaisons natives** confirment
des compromis ; aucune composition ne préserve tous les succès bornés mesurés
et aucune ne résout les deux grands exacts standard aux caps originaux.

La composition minimale n'est donc pas un remplacement validé. Les coupures
d'intervalles réduisent le travail sur l'aller24 borné, **588893→353991**, mais
refusent le retour24 et ses variantes d'ordre/repère. Leurs huit exacts refusent
aussi : sept au travail, le mixte aller aux 4096 nœuds, après992285 contrôles.
Les coupures ponctuelles atteignent les 4096 nœuds sur les exacts standard avec
537103/488976 contrôles. Réduire le coût d'une coupure ne suffit pas à réduire
la recherche combinatoire. Un refus de quota ne prouve pas l'infaisabilité.

## Cinq catégories de preuve

1. **Isolation et substitution.** Copie de la bibliothèque/du runner de la
   référence ; un seul objet de production changé parmi384 pour chaque essai,
   les383 autres identiques par SHA. Commandes GCC originales, O3/NDEBUG et
   warnings en erreurs conservés. Interfaces de domaine/recherche statiquement
   vérifiées, budgets et objectifs partagés. Bibliothèque et runner livrés
   restent identiques ; aucun mode, ABI, transport C/Java ou contrôle Studio ajouté.
2. **Oracles finis et anciennes régressions.** Trois contrats natifs par essai,
   **24 passages frais**, dont **3456 modèles physiques par essai**, exact1 et
   borné1,25/2 : faisabilité, optimum/bornes, corps balayés,24 refus contrôlés
   et libération des leases. CSV conservés, assertions natives inchangées.
3. **Propriétés des partitions.**12825 rectangles entiers exhaustifs,16 limites
   larges ;165 filtres d'intervalles,495 points d'interruption et quatre propriétés
   de clés/owners immuables.8192 catalogues de bicliques et4816896 couples
   cartésiens : exclusions certifiées, enfants disjoints et couverture exacte
   du complément. Ces fixtures supplémentaires ne constituent pas un oracle
   physique universel ni une revue architecturale globale.
4. **Consommateurs et variations.**58 rapports/scènes Studio natifs, mêmes
   entrées et plafonds1M/4096/64MiB,1800 pas/timeout120s. Le domaine d'intervalles
   rejoue les18 catalogues : aller/retour, profils mixtes, ordre et repère.
   Les autres compositions couvrent les comparaisons standard retenues dans
   `measurements.json`. Configuration consommée, corps et arrivées vérifiés ;
   refus sans routes publiées. Aucun verdict CPU, RSS ou physique hôte annoncé.
5. **Attribution transparente.** L'observateur readonly compte uniquement les
   inspections déjà facturées de la liste des composantes relatives. Son replay
   du retour24 borné est identique à la composition de sa référence hors champs
   de durée :10934 appels/10933 complets,258780 visites,34 composantes au maximum.
   Cela représente25,878% du million ; les autres étapes ne sont pas classées
   par cet observateur. L'index sparse améliore l'exploration exacte de l'essai
   à sauts,898→2620 et933→2593 nœuds, mais ne débloque pas les exacts.

Les replays et builds privés ont pu se chevaucher ; aucun temps comparatif
n'est qualifié. Recast, ABI/Java, anciens consommateurs et gate temporel du
[code livré](../cbs-entry-slope-20261011/README.md) restent ses preuves datées ;
ils n'ont pas été réexécutés pour ces compositions refusées.

## Compositions mesurées

| Essai | Changement privé | Limite observée |
| --- | --- | --- |
| Minimal | Domaine d'options et services originaux | Aller24 borné et retour12 régressent ; deux exacts au million |
| Minimal relatif | Même domaine, participants fixés via cache relatif booléen | Aller24 borné régresse ; deux exacts au million |
| Intervalles | Complément deA, ouA avec complément deB, autour d'un rectangle dangereux certifié | Trois retours24 bornés régressent ; huit exacts refusés |
| Bicliques | Unions de routes/intervalles dont chaque couple est certifié dangereux | Retour24 borné régresse ; deux exacts au million |
| Ponctuels | Sous-ensemble dangereux d'un seul délai relatif, contrat distinct des composantes complètes | Deux exacts aux nœuds ; deux24 bornés au million |
| Sauts | Domaine d'options ; départs sautant les composantes complètes contre les participants fixés | Deux24 bornés et deux exacts au million |
| Sauts indexés | Cache sparse PMR par paire d'agents/routes, mêmes certificats | Davantage de nœuds exacts explorés ; quatre24 toujours au million |
| Ancrage degré | Même composition, participant fixé choisi par conflits courants puis arrivée | Deux12 améliorés ; quatre24 toujours au million |

Ces overlays sont des entrées de validation, hors sources/runtime de production.
Les essais à départ adapté empruntent encore le prédicat relatif décoré :
l'ordre des callbacks et la séparation diagnostic du contact retenu/existence
du contact participant ne sont pas qualifiés. La revue Clang/cognitive/SRP
transversale, la mémoire totale et les plateformes autres que ce build restent
ouvertes. Aucune conformité globale n'est déduite des passages finis.

![Trois comparaisons représentatives](comparaison.png)

Bleu : arrivée vérifiée ; rouge : refus de quota ; même échelle de travail.
Les six colonnes décrivent les modes réellement consommés, pas les durées CPU.

## Suite du diagnostic

Une comparaison séparée à contraintes globales et géométrie native est en cours.
Les [bicliques du CBS continu](https://ojs.aaai.org/index.php/SOCS/article/view/31553)
ont motivé les coupures, mais leur gain publié ne constitue pas une garantie RGN.
[Lazy CBS](https://ojs.aaai.org/index.php/ICAPS/article/view/3471) et
[SMT-CBS continu](https://ojs.aaai.org/index.php/SOCS/article/view/18490)
motivent l'étude des contraintes apprises globalement. Leurs formulations et
objectifs ne sont pas automatiquement ceux de nos catalogues finis. Une
référence externe ne qualifie ni un moteur natif, ni ses budgets, ni sa mémoire.

## Intégrité et reproduction

`evidence.zip` conserve les commandes/logs, oracles, scènes, rapports, sources
de dépendances et objets compilés ; `producers.zip` les overlays, fixtures et
producteurs. `manifest.json` lie chaque entrée à son SHA256 ; CRC et SHA revérifiés.
Les bibliothèques/runners privés complets restent sous `build/`, avec leur
référence. Décompresser les dossiers sous `build/` du commit454c3d2b, réutiliser
le build CMake décrit par les commandes, puis les producteurs propres à chaque
essai. L'image utilise `tools/visualization` ; elle a été inspectée.
