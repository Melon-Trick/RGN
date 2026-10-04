# CBS : fermeture, propagation et clones observés

PLAN-001 / ARCH-001, **4 octobre 2026**, référence `266ccd31`.
Profil expérimental isolé ; aucun observateur intégré en production.
La bibliothèque et le runner reconstruits sont bit-identiques au lot des
[masques compacts](../cbs-route-mask-storage-20261004/README.md).
Les dix scènes reproduisent tous les champs hors chronométrage : routes,
coûts, états, contrôles, scratch, arrivées et diagnostics physiques.

## Cinq catégories

1. **Fermeture/matrices** : deux substitutions du port, chacune **2 520 cas /
   27 240 préfixes**, 474 900 cellules payées exactes, 500 fermetures admises.
   Source native figée et oracle Floyd indépendant ; matrices partielles/finales,
   faisabilité, parent immuable et leases exacts. Tailles1/2/3/8/24/64,
   caps7/32767/32768/INT64_MAX/4, trois parents, sept gaps, deux orientations,
   dispositions dense/diagonale implicite/int16. Classification des cellules
   visitée vérifiée indépendamment ; aucune mutation sur diagonale, ligne `to`
   ou colonne `from` dans ce contrat de parent fermé sans cycle positif.
2. **Propagation/contrôles** : **540 cas /7 560 préfixes**, 4 745 demandes de
   relèvement et 159 cas refusés ; callbacks, ticks, statut et travail exacts
   contre la source figée. Minima exacts, grille grossière et refus d’oracle ;
   **35 grilles incompatibles** sur un cycle nul refusent au quota explicite,
   sans garantie de progrès général. Deadline n’est pas simulée par ces préfixes ;
   budgets et annulation le sont. Quatre gardes d’admission, propriétaires
   indépendants/deux threads, nouveaux compteurs à zéro et overflow explicite.
3. **Anciens consommateurs** : cinq tests CBS recompilés contre les interfaces
   instrumentées et bibliothèque isolée passent. Le build restauré passe le
   scope CBS de `development.py`. La .a et le runner natifs retrouvent exactement
   leurs SHA du lot266ccd31 ; Recast18/coordination35/Java/publication et les
   timings conservent leurs preuves datées, sans nouvelle campagne globale.
   Le streaming en échec/inconclusif reste conservé, aucun seuil assoupli.
4. **Studio** : dix profils12/24, deux directions, corps/ordre/repère ; mêmes
   quotas et configuration. Chaque demande admise, cellule modifiée, minimum
   relevé, relèvement physique, clone/publication est distingué ; les opérations
   interrompues ne sont pas annoncées terminées. Deux12 arrivent ; huit24
   restent refusés au million, zéro arrivée, hôte `not_simulated`.
5. **Architecture/isolation** : port emprunté noexcept, compteurs locaux sans
   allocation et observer désactivé explicitement ; aucune dépendance globale.
   Helpers de valeurs d’observation séparés des algorithmes ; reporters RAII
   non copiables, I/O après destruction du verrou. Lint strict3 et inventaire
   cognitif conservés : split13/fermeture8/propagation19, helpers≤3 ; gardes
   imports Java/RGN/IDE/diff passent ; figure inspectée.
   Le stack diagnostic n’appartient pas au scratch PMR : aucun verdict CPU,
   mémoire totale ou conformité globale. Aucune source supprimée/package vidé.

| Scène | Cellules modifiées / fermeture payée | Minima relevés / propagation payée | Relèvements physiques exacts / sauts | Admissions redondantes |
| --- | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 6597/43200 | 342/86400 | 342/0 | 0 |
| catalog-12-volume-True | 126/864 | 6/1728 | 6/0 | 0 |
| catalog-24-volume-False | 5588/64512 | 154/129024 | 154/0 | 0 |
| catalog-24-volume-True | 2764/40320 | 75/80640 | 75/0 | 0 |
| catalog-24-volume-False-mixed | 6200/82023 | 142/163584 | 142/0 | 0 |
| catalog-24-volume-False-order | 5216/62208 | 143/124416 | 143/0 | 0 |
| catalog-24-volume-False-transform | 5050/61056 | 137/122112 | 137/0 | 0 |
| catalog-24-volume-True-mixed | 5560/71424 | 141/142848 | 139/0 | 0 |
| catalog-24-volume-True-order | 3051/43776 | 81/87552 | 81/0 | 0 |
| catalog-24-volume-True-transform | 3250/45504 | 84/91008 | 84/0 | 0 |

![Opérations mesurées dans les dix scènes natives](operations.png)

Violet/bleu : modifications effectivement constatées ; gris : autres cellules
payées. Échelle commune en pourcentage, ratios natifs annotés. Les changements
de minimum intermédiaires ne sont pas des arrivées ni un gain CPU prédit.
Les nombres de passes, clones, octets clonés et publications restent dans
`measurements.json`, avec starts/completions et éventuels refus partiels.
Sur ces dix scènes, les1 303 relèvements physiques réussis sont exacts,
aucun saut ni admission temporelle redondante observés. Une réutilisation
supplémentaire de matrice fondée sur les admissions redondantes n’est donc
pas essayée à ce stade ; les partitions de routes partagent déjà leur matrice.

Prochaine action : comparer sous contrat une propagation de matrice fermée qui
termine après une passe seulement lorsque tous les relèvements physiques sont
exacts ; garder l’original pour les sauts, les refus et les contrôles interrompus.
Prouver d’abord ticks/matrices/contrôles, puis rejouer les consommateurs et
retenir seulement un candidat sans hausse du scratch courant. Les petites
fractions observées ne justifient pas de supprimer les contrôles sans preuve.
PLAN-001/ARCH-001/REG-002 restent ouverts ; pas de garantie universelle.

Incident de validation : le `/tmp` WSL a disparu deux fois ; les mesures
non archivées ont été écartées et l’environnement reconstruit. Les fichiers de
travail gardent leurs points d’entrée Linux `/tmp` avec backing Linux persistant.
Le producteur de la grille grossière a initialement omis son quota fini ; seul son
processus a été arrêté, puis les refus bornés conservés. Ces incidents ne sont
pas des validations natives. Les comptes ci-dessus proviennent des runs finaux.

`evidence.zip` : **149 entrées /1288220 octets**,
SHA-256 `5a2cd1a38d582cb9f7c69fe0e781924a8092bf3ccc27867bf87bc6425147d60d` ; CRC/hashes/contenu relus.
