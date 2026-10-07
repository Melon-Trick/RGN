# CBS livré : budget de travail par phase

PLAN-001 / ARCH-001, **7 octobre 2026**, référence `b0ffc260` ;sources/binaires
de production inchangés. Diagnostic isolé sur **l'algorithme livré**, sans les
guidages de conflits privés des lots précédents.

## Résultat et prochaine action

Les cinq replays conservent exactement tous les champs non temporels de la
production au facteur1,25 :résultat/objectifs/routes/travail/états/PMR/mémoire
retenue/sécurité. Les deux12 arrivent ;les retours24 standard/ordre/repère restent
au million,4096 nœuds/64MiB. Refus sûrs, pas une preuve d'impossibilité physique.

Sur les trois retours,**691603/645078/645469** unités vont aux préparations,
soit69,2%/64,5%/64,5% ;**162789/209309/208950** vont aux partitions. Les choix
du conflit consomment23246/22942/22942 et environ120000 restent hors scopes
(préparation amont, admissions/expansions et phases non instrumentées). Le
million n'est pas le nombre de pops CBS. La cause observée est le coût cumulé
des préparations et partitions de ce préfixe, pas seulement un mauvais compte
de conflits ou une file Open lente.

Préparations absentes :61724/18222/18222 unités ;dernière préparation standard
interrompue1100, dernières partitions ordre/repère754/395. Interrupted signifie
un scope déroulé avant retour normal ;il ne classifie pas à lui seul la cause
(quota/annulation/admission hôte/autre exception). Les exceptions originales
et unités déjà admises sont conservées. Aucun relevé ne lit une nouvelle paire.

Prochaine action :comparer les priorités immuables de plancher et de progression
des choix de routes au coût guidé, derrière leurs contrats, sans nouveau champ
de Node ni calcul géométrique gratuit. Les données de routes sont un **rang
ordinal**, pas une distance ni un critère de succès :une solution peut encore
laisser plusieurs routes autorisées. Si ces préférences échouent, instrumenter
les sousphases de préparation avant de changer la géométrie, le cache ou les
preuves d'exclusion. Même exact, mêmes plafonds et anciens consommateurs.

Les travaux [f-Aware](https://ojs.aaai.org/index.php/AAAI/article/view/17453)
motivent l'examen des planchers des enfants, mais classent des conflits dans un
modèle MAPF ;un tri d'Open par plancher ne les implémente pas. Les
[partitions disjointes](https://ojs.aaai.org/index.php/ICAPS/article/view/3487)
évitent des feuilles partagées ;RGN possède déjà ses partitions routes/contraintes
disjointes. Leurs gains externes ne sont pas transférés à ce catalogue physique.

## Contrats, architecture et cinq catégories

1. Ports `CbsWorkProgress`/`CbsWorkTraceObserver` non copiables/mobiles, lecture
   synchrone noexcept du compteur original et events copiés. Adapter du compteur,
   RAII, wrappers de préparation/sélection/partition et report dans leurs fichiers
   du souspackage CBS ;pas de singleton, callback retenu ou copie d'algorithme.
   Contexte emprunté propagé avecConflict ;consommateurs partagés inchangés.
2. Scope unique, absence/interruption/présence/restart/deadEnd/goal distingués,
   exception hôte originale préservée. Tests de cinq frontières nesting/absence/
   interruption/ports nuls et contexte, snapshots de formes, deux threads isolés.
   Intervalles **inclusifs** :la préparation de racine est imbriquée. L'analyse
   enlève ce chevauchement et vérifie exactement l'union et le ledger original.
3. Par build :768 graphes appariés/1536 recherches/393216 combinaisons d'oracle,
   trois échelles, exact1 et borné1/1,25/2 ;résultats/options/coût/travail/admission/
   pic/nombre d'allocations PMR égaux avec ou sans relevé. Clang22/GCC13 Linux,
   GCC13 Windows,ASan/UBSan,NDEBUG passent. Report4096 événements/trois dropped
   pour4099 soumissions ;les cinq scènes physiques n'ont aucune perte.
4. Une unité native réelle avec tous ses headers privés dans la revue stricte,
   maximum13/seuil17 inchangé. Premier refus de special-member-functions sur
   les deux ports corrigé explicitement ;log/sources initiaux retenus. Binaires
   bibliothèque/headless **byte identiques après cette correction**, cinq replays
   transférés par SHA et quatre contrats/revue finaux rerun ;aucun seuil relaxé.
5. Cinq scènes physiques Studio, corps balayés/caps/configuration consommée et
   ressources d'origine. Figure tools/visualization issue des comptes natifs puis
   inspectée :bleu préparation,violet partition,orange conflit,vert racine hors
   préparation,gris hors scopes ;somme exacte, axes communs, aucun verdict CPU.
   Source64/bibliothèque/headless de production identiques au lot public CBS,
   conservant ses preuves C++/C/Java/Studio/Recast/anciens consommateurs par SHA.

Le report alloue **327680 octets heap privé hors PMR** avant les locks et écrit
après leur libération ;lecture/enregistrement sans allocation ni charge. Ce
surcoût n'est pas qualifié pour le produit. Aucun Node agrandi, API/ABI/mode
public changé, mémoire totale/CPU/timing du diagnostic ou qualification globale.
ARCH-001/PLAN-001 et les trois retours restent ouverts.

![Comptes natifs par phase, mêmes quotas](travail.png)

| Catalogue | Travail total | Préparation | Partition | Choix du conflit | Hors scopes |
| --- | ---: | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 220537 | 153690 | 7761 | 1501 | 56844 |
| catalog-12-volume-True | 273689 | 193676 | 21506 | 1630 | 56757 |
| catalog-24-volume-True | 1000000 | 691603 | 162789 | 23246 | 120473 |
| catalog-24-volume-True-order | 1000000 | 645078 | 209309 | 22942 | 120540 |
| catalog-24-volume-True-transform | 1000000 | 645469 | 208950 | 22942 | 120508 |

La racine exclusive741/120/1889/2131/2131 complète ces lignes jusqu'au total ;
la racine inclusive ne s'ajoute pas à la préparation. Les métriques peuvent
différer du prototype complet précédent :ici aucun conflit supplémentaire n'est
lu et les tailles de Node restent celles du produit.

## Reproduction et intégrité

Archive des sources/SHA, fixtures et producteurs, commandes des quatre builds,
substitution d'un seul objet natif privé, scènes/events/rapports, analyse exacte,
rejeu initial et transfert final par identité, revue rouge/verte. Sources livrées
jamais remplacées, binaires privés exclus de l'archive avec leurs identités
enregistrées. Live Linux/tmp puis copie avant sortie WSL ;référence détachée
2c63cb3b vérifiée et alias compile_commands recréé, format Git commun inchangé.
Manifest CRC/SHA contrôlé sous Linux et Windows et sur les objets Git committés.
Les déclarations de ports corrigées ne changent aucun code émis ;aucun rejeu
inchangé répété pour un faux verdict de campagne globale. Aucun ticket clos.
