# CBS : transitions de recherche observées

PLAN-001 / ARCH-001, **7 octobre 2026**, production `dcd8da7a` ;algorithmes
CBS de `78fc4abe` inchangés. Diagnostic isolé sur le relevé complet payé
[précédemment refusé](../cbs-paid-guidance-20261007/README.md), pas un nouveau mode.

## Résultat et prochaine action

Cinq replays au facteur1,25 conservent exactement tous les champs non temporels
de la référence privée complète :résultat, objectif, routes, travail facturé,
états admis, pic PMR, mémoire retenue et sécurité physique. Les deux12 arrivent ;
les trois retours24 standard/ordre/repère restent refusés au million de contrôles,
4096 nœuds/64MiB. Aucun quota augmenté et aucun guidage intégré.

Sur les retours,107/142/142 nœuds sont sélectionnés, bien moins que le compteur
de travail géométrique ;132/164/164 enfants préparés sont observés. Les planchers
hérités augmentent pour62,9%/58,5%/57,9% des enfants, tandis que les conflits
courants diminuent pour30,3%/26,8%/26,8%. Les nœuds sélectionnés gardent au moins
dix axes de routes ouverts ;les derniers en ont10/12/12. Ce n'est pas une preuve
qu'il faut tous les fixer :les arrivées12 peuvent garder des routes alternatives.
Le résultat situe une difficulté dans ce préfixe exploré, pas une impossibilité.

Prochaine action :observer le **travail facturé par préparation et partition**,
y compris absence/interruption, puis comparer une estimation de sélection sous
contrat au coût guidé. Les24/35/35 parents sans enfant préparé enregistré mêlent
refus de préparation/absence et la dernière expansion censurée par le quota ;
ne pas les appeler tous des impasses ni attribuer le million aux seuls pops.
Conserver la sélection exacte, les garanties bornées, les mêmes plafonds et les
trois refus ;pas de règle d'identité de scène ni de lecture physique gratuite.

## Estimation hors ligne et référence scientifique

[EECBS, section3.4](https://ojs.aaai.org/index.php/AAAI/article/download/17466/17273)
utilise les erreurs parent/enfant pour estimer le coût futur et une sélection
EES. Son meilleur enfant dépend de l'estimation apprise ;son modèle suppose
une moyenne représentative des erreurs. Ici, deux choix **hors ligne** sont
calculés :objectif puis conflits, et plancher puis conflits. Ce ne sont pas les
meilleurs enfants EECBS et aucune recherche estimée n'est exécutée.

Pour le premier choix,1−moyenne(conflits enfant−conflits parent+1) vaut environ
0,2195/0,1869/0,1776 sur les retours. Ces dénominateurs positifs ne suffisent pas
à qualifier un apprentissage :seuls les enfants préparés avec succès figurent
dans ces mesures ;le dernier parent interrompu est exclu. Les moyennes sont
conditionnées par le guidage déjà exécuté, pas une distance admissible ou un
échantillon uniforme de l'espace. Un éventuel calcul en ligne doit conserver
un fallback explicite pour manque d'évidence/dénominateur non positif/non fini,
un snapshot immuable de score pendant chaque sélection et aucun coût physique
gratuit. Les bénéfices externes d'EECBS ne sont pas transférés à RGN.

## Architecture et cinq catégories de validation

1. Port synchrone emprunté `CbsSearchTraceObserver`, events copiés et noexcept ;
   aucun Node/span retenu. Préparation racine/enfant, admission, sélection et
   succès distingués ;serial de préparation non assimilé à une identité admise.
   Politiques routes/fixed/unknown séparées sous concept de forme, composition
   par capacités ;snapshot pur partagé. Tests de largeur8/32/64,flags/unknown,
   différences d'options, copie après mutation et propagation avec le contexte.
2. Report query-local non copiable/mobile,**2752512 octets** de buffer
   heap privé hors PMR, allocation avant les locks et I/O après leur libération.
   Enregistrement sans allocation, capacité16384/suffixe explicitement refusé.
   Frontière16387 événements :16384 retenus/trois dropped ;port nul/désactivé.
   Les cinq traces physiques ont zéro perte. Capture précédente6224 octets
   stack et croissance privée8 octets/nœud toujours hors qualification produit.
3. Par build,768 graphes appariés/1536 recherches/393216 combinaisons d'oracle
   indépendant ;trois échelles, exact1 et borné1/1,25/2. Trace activée/désactivée
   conserve **résultat/options/coût/travail/admission/pic/allocation PMR**,
   avec relevé complet identique dans les deux branches. Snapshot/parents/planchers
   et succès vérifiés. Clang22/GCC13 Linux,GCC13 Windows,ASan/UBSan,NDEBUG passent.
4. Une unité native réelle et tous ses headers privés dans la revue stricte ;
   maximum13, seuil17 inchangé. Moteur/domaines/admission/objectif/déduplication/
   rétention/certificats restent partagés. Aucune taille de Node supplémentaire
   par rapport au prototype complet ;ce prototype reste impropre à intégrer
   puisqu'il pénalise encore le profil exact. Pas de conformité globale annoncée.
5. Cinq scènes Studio physiques avec oracle de corps balayés, quotas et
   consommateur/configuration inchangés, identité complète hors temps. Figure
   générée par tools/visualization depuis les événements puis inspectée :
   bleu=plancher augmenté,violet=conflits réduits, proportions sur axe commun.
   Sources64/bibliothèque/headless de production inchangés, conservant par SHA
   les preuves du [lot public](../cbs-bounded-public-20261007/README.md).
   Aucun timing/CPU/mémoire totale du diagnostic, API/Java/Studio public ou rejeu
   Recast global de ce prototype qualifié. ARCH-001/PLAN-001 restent ouverts.

![Transitions mesurées, mêmes quotas](transitions.png)

| Catalogue | Parents sélectionnés | Enfants préparés | Plancher inchangé | Conflits réduits | Parents sans enfant enregistré |
| --- | ---: | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 22 | 42 | 28 | 8 | 0 |
| catalog-12-volume-True | 25 | 49 | 31 | 9 | 0 |
| catalog-24-volume-True | 107 | 132 | 49 | 40 | 24 |
| catalog-24-volume-True-order | 142 | 164 | 68 | 44 | 35 |
| catalog-24-volume-True-transform | 142 | 164 | 69 | 44 | 35 |

Les enfants sont observés **avant admission canonique**, y compris les doublons
éventuels. Les signatures mask_reduced/mask_unchanged décrivent les masques
observés, pas une preuve du type exact de partition ni de cardinalité. Les
préparations absentes/interrompues et leurs enfants non publiés sont exclus.

## Intégrité, limites et reproduction

Archive des overlays/private-source SHA, commandes de compilation/substitution
d'un seul objet natif, producteurs, fixtures, quatre builds, revue, scènes,
rapports/events et analyse. `input/complete_fixture.cpp` restaure l'entrée de
qualify_cbs_search_trace.py au chemin build indiqué. Le producteur de préparation
restaure les sources finales du rapport précédent et vérifie leurs SHA ;macro3
conserve le relevé complet payé. Builder/revue partagés archivés avec les wrappers.
La bibliothèque et le headless livrés ne sont jamais remplacés ;le binaire privé
n'est pas dans l'archive, ses identités et sa commande de lien y figurent.

Une première assertion du producteur refusait le formatage multi-ligne de
l'initializer emprunté ;remplacement limité/contrôlé corrigé avant compilation,
sans changement de contrat. Figure Windows refusée faute de matplotlib ;figure
retenue générée sous Linux, aucune installation ni changement de dépendance.
Sous WSL les preuves live vont dans/tmp puis sont copiées avant fin de processus,
car la relance peut perdre/tmp ;la référence détachée2c63cb3b est vérifiée et son
alias compile_commands est recréé sans modification du dépôt Git commun.
Archive CRC et manifest SHA contrôlés sous Windows/Linux. Aucun ticket clos.
