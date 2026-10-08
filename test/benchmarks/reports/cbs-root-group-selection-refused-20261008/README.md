# CBS : sélection de triangle payé à la racine refusée

PLAN-001 / ARCH-001,8 octobre2026,produit `5dea0111`.
**Les six racines ne possèdent aucun triangle de certificats positifs complets
sélectionnable.** Les scans terminent,mais aucun solve de groupe n’est appelé.
Ils ajoutent288 contrôles aux deux cas12 et1218 aux quatre cas24 ;aucun gain
de borne. Cette sélection privée reste exclue de main ;l’oracle fini de groupe
qualifié précédemment n’est pas rejeté par ce résultat.

## Quatre catégories

1. **Contrats et quatre builds.** Clang22/GCC13 Linux,GCC13 Windows et
   ASan/UBSan NDEBUG. Les18 432 optima de projection,11 refus/sept interruptions,
   substitutions et bit63 historiques restent passants. Diagnostic une seule
   fois après stabilisation initiale,lecture des minimums complets déjà payés,
   selection exacte de triangles positifs.64 graphes de sélection/six refus
   (absence,NoPath,normalisé,nonpositif,hors lattice,infini) ;douze cas de
   diagnostic (succès,absence/preuve manquante,métadonnées absentes,rappel,
   quatre interruptions de contrôle,PMR,nœuds,hôte). L’énumération indépendante
   et les anciens768 graphes/288 optima/393216 identités sont conservés.
   Aucun nouveau solve de paire dans la sélection ;quand le groupe est choisi
   dans la fixture,le solve partagé paie les ressources parentes et ne modifie
   ni le nœud ni la borne livrée. Ces fixtures n’établissent pas encore le
   comportement du solve de groupe sur les trajectoires Studio réelles.
2. **Architecture,strict et binaires.** Contrat de sélection,politique du
   premier triangle positif,scope RAII des tentatives,diagnostic unique et
   propriétaire de rapport séparés ;moteur fini et mapping partagés du lot
   précédent. Captures scalaires/noexcept,sans allocation ;rapport emprunte
   le compteur de travail et écrit après libération du verrou de table. Les
   éventuels verrous détenus par un appelant externe ne sont pas qualifiés.
   Rapport non copiable/non déplaçable ;interruption enregistrée sans être
   avalée ou convertie en NoPath. Strict fixture/tous nouveaux headers et
   cognitive≤17,natif/relative/report propres. Refus de switch de fixture,
   propriété/inclusion et alias temporaire concurrent conservés,réparations
   sans suppressions. Les binaires finaux ont été reconstruits avant les
   replays avec tous les headers courants ;l’inclusion initiale via l’alias
   pointait encore sur les commentaires plus anciens d’un header d’identités.
   Aucun Node/entrée/ABI produit modifié. Buffer privé16 copies scalaires sur
   pile,hors PMR ;aucune perte dans le scope,aucune mémoire totale qualifiée.
3. **Douze replays physiques.** Six contrôles et six sondes :deux catalogues12,
   quatre24 (aller/retour/ordre/repère). Les six contrôles reproduisent tous les
   champs historiques hors temps. Les deux12 arrivent dans les deux variantes,
   mêmes routes/objectifs/admissions et PMR ;la sonde ajoute288 contrôles.
   Les quatre24 restent à1000000 contrôles,caps4096 nœuds/64MiB inchangés et
   sécurité conservée. Trois perdent une admission,un conserve202 ;ne pas
   déclarer les sondes identiques aux contrôles. Les quatre autres grands cas,
   Recast,Java,GUI et timings contrôlés ne sont pas rejoués dans ce lot privé.
4. **Mesures,provenance et figure.** Six records complets,sans perte,aucun
   groupe sélectionné,aucune admission pendant la sélection. `status=0` est
   ici la valeur par défaut d’un résultat qui n’a pas été calculé :ce n’est
   ni un refus de capacité du solveur ni un certificat NoPath. Lectures de
   coûts facturées et scans payés,aucun crédit ou solve gratuit. Ledgers de
   dépendances compilées/Git distincts,copies privées comparées aux sources
   du build final,CRC/SHA Windows/Linux et objets committés vérifiés. Figure
   inspectée ;aucun gain CPU ou optimum physique global revendiqué.

![Coût de la sélection à la racine](root-selection-cost.png)

Bleu :contrôles payés par le scan ;brun :admissions perdues sous le quota.
Les deux cas12 atteignent la cible ;les quatre24 restent refusés.

| Cas | Scan supplémentaire | Groupes choisis | Admissions contrôle → sonde | Arrivées |
| --- | ---: | ---: | ---: | ---: |
| 12 aller | 288 | 0 | 817 → 817 | 12 |
| 12 retour | 288 | 0 | 53 → 53 | 12 |
| 24 aller | 1218 | 0 | 369 → 368 | 0 |
| 24 retour | 1218 | 0 | 191 → 190 | 0 |
| 24 ordre | 1218 | 0 | 202 → 202 | 0 |
| 24 repère | 1218 | 0 | 224 → 223 | 0 |

## Conséquence et prochaine action

L’absence de triangle dans les minimums complets retenus à la racine ne prouve
pas l’absence de conflits physiques à trois,ni l’inutilité d’une borne conjointe.
La sélection attend une information dont la préparation initiale ne dispose
pas dans ce scope. Ne pas activer ce scan ni essayer de gagner en répétant les
mêmes lectures. Le gain conjoint du modèle fini précédent reste distinct de
ce résultat ;aucun solve de groupe physique n’a été qualifié ici.

Préparer une sélection distincte fondée sur les conflits physiques observés,
avec probes payés et contrat propre,ou sur un snapshot retenu ultérieur où
une dépendance commune est effectivement présente. Mapper les indices et
annoncer les contraintes prises en charge. Recomposer ensuite la borne
conjointe avec des bornes payées sur des groupes extérieurs disjoints ;une
borne du seul groupe plus les unaires extérieurs peut être plus faible que
le fold déjà livré. Oracle indépendant,refus/budgets et mesure du coût avant
activation. Ne pas inventer de certificats positifs pour forcer une sélection.

La capacité de l’oracle précédent reste `routeMasks`,différences temporelles
parentes non supportées. Exact large conserve ses huit refus historiques ;
le mode borné conserve ses preuves datées. Aucun ticket clos,remaining ouvert.
[Contrat fini et cinq catégories](../cbs-projected-group-contract-20261008/README.md).
Sources,commandes,logs et refus retenus dans evidence.zip ;binaires sous build
avec SHA. Aucun quota,seuil ou contrôle historique retiré.
