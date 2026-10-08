# CBS : paire certifiée et contact, borne globale encore dominée

PLAN-001 / ARCH-001, 8 octobre 2026, produit `65b6289c`.

**Ancrer le groupe dans une preuve payée améliore le diagnostic, mais n'apporte
aucune borne globale supérieure.** Six groupes sont résolus ;deux12 arrivent,
quatre24 restent au quota. La projection égale la borne livrée à l'aller24,
et reste inférieure ailleurs. Sélection privée non activée.

## Cinq catégories de validation

1. **Sélection indépendante et anciens lots.** Deux configurations, quatre
   builds chacune :Clang22/GCC13 Linux,GCC13 Windows,ASan/UBSan,NDEBUG.
   Par build,294912 combinaisons :64 graphes de certificats×64 graphes de
   contacts×24 permutations×3 échelles. Une liste indépendante de tous les
   triplets admissibles vérifie le choix, les identités et les masques ;les
   contacts à temps zéro restent présents. Seize frontières :six métadonnées
   non positives/incompatibles,neuf interruptions et refus host. Anciens144
   graphes de preuves/17 frontières,86016 compositions/21 frontières,deux
   séries18432 projections,route63 et768/288/393216 contrats conservés.
   Huit configurations et quatre factories privées passent.
2. **Architecture, ressources et rouge/vert.** Nouvelle politique dans son
   fichier, derrière le contrat de sélection commun ;table immuable dense et
   composition centrale. Prédicat de paire positive extrait et partagé avec
   la sélection historique ;parcours de seed/contact distinct de la géométrie
   et du remapping. Seed :surcoût déjà certifié sur la même grille ;contact :
   observation physique sans preuve de coût/cardinalité. Aucun nouveau solve
   de paire,callback ou allocation de sélection. Lectures canoniques,IDs
   distincts,admissions des scans/probes/mappings et exceptions conservées.
   Le mutant qui impose deux contacts au lieu d'un compile puis échoue sur
   l'oracle indépendant. Strict des deux fixtures/headers≤17 et natif propre,
   sans suppression nouvelle. Erreurs initiales de fixture dupliquée,nom
   de preuve,alias GCC et import direct conservées puis réparées.
3. **Dix-huit replays physiques.** Six contrôles,six sondes physiques
   historiques,six sélections certifiées ;deux12,quatre24,aller/retour,ordre
   et repère. Les deux séries historiques reproduisent leurs métriques hors
   temps. Tous respectent sécurité et caps1000000/4096/64MiB. Les six nouveaux
   groupes calculent leur optimum ;deux12 arrivent et quatre24 restent au
   million. Trois admissions privées à l'aller24,treize ailleurs et huit
   sur chaque12 ;aucune amélioration des arrivées.
4. **Bornes et coût séparés.** Chaque groupe retrouve une paire positive
   complète,deux preuves absentes. Deux12 :optimum conjoint égal à la borne
   des seules preuves connues,marge zéro. Quatre24 :marge0,40000002086162567
   ou0,6000000312924385 sur les preuves disponibles ;cela ne compare pas
   l'optimum conjoint à tous les optima de paire. Projection117,73333947360516
   égale la borne livrée à l'aller ;118,83333953097463 et118,96667287126184
   restent sous119,00000620633364 et119,13333954662085. Aucun gain utile.
   Petits totaux692602/166403 contre691078/164664 pour la sonde physique :
   plus de travail et huit admissions de plus. Coût de tentative et compte
   global sont mesurés séparément ;aucun temps CPU ni optimalité globale.
5. **Provenance et figure.** Les44 sources finales correspondent aux copies
   de build,fixture incluse ;référence Linux2c63cb3 vérifiée,headers main après
   les privés. Ledgers working/Git distincts,CRC/SHA vérifiés et delta contre
   le relevé précédent. Refus/producteurs retenus ;figure du framework avec
   axes communs inspectée. Seize paquets de preuves,4224 octets sur pile,
   aucun record perdu. Mémoire totale/verrous externes/global non qualifiés.

| Cas | Tentative physique | Tentative certifiée | Admissions privées certifiées | Arrivées |
| --- | ---: | ---: | ---: | ---: |
| 12 aller | 1397 | 10041 | 8 | 12 |
| 12 retour | 1397 | 12360 | 8 | 12 |
| 24 aller | 71931 | 22508 | 3 | 0 |
| 24 retour | 105418 | 85795 | 13 | 0 |
| 24 ordre | 104065 | 85001 | 13 | 0 |
| 24 repère | 103118 | 85001 | 13 | 0 |

![Sélection certifiée](paid-contact-comparison.png)

Bleu :arrivée vérifiée ;rouge :refus au quota. Barres :comptes totaux natifs,
le tableau isole les tentatives. Une tentative moins chère ne démontre pas
une meilleure recherche ni un gain CPU.

## Décision et suite

Ne pas activer la sélection. Capturer les contraintes de paire déjà payées
à cette même racine,avec la borne conjointe,puis certifier hors ligne la marge
possible d'une agrégation conservant les liens croisés. Distinguer faiblesse
de la projection et perte de l'agrégation extérieure avant d'implémenter un
nouveau calcul. Un solveur numérique ne proposera que des certificats à
vérifier exactement ;aucune paire absente n'est déclarée indépendante.
Aucun double comptage,solve gratuit,crédit ou quota augmenté.

Les [heuristiques WDG](https://www.ijcai.org/proceedings/2019/0063.pdf),§3–6,
distinguent contact courant et dépendance entre alternatives ;aucun gain
publié n'est transféré à RGN. Le choix de ce seed est une hypothèse RGN testée,
pas une recommandation garantie par l'article.

Capacité relative :masques canoniques,horizon fini,objectif d'arrivée préparée
et admission temporelle du même snapshot ;différences parentes/identités
éliminées non supportées. Quatre autres grands cas,Recast,Java,GUI et timings
contrôlés non rejoués. Node88/104,entrées64/56 et ABI1.122 inchangés ;exact
large conserve huit refus et le borné ses arrivées datées. Aucun ticket clos.
[Relevé précédent](../cbs-group-pair-proof-20261008/README.md).
Sources finales,delta,producteurs,scènes et refus dans evidence.zip ;binaires
privés sous build avec SHA. Aucun seuil ni ancien test supprimé.

Schéma du relevé :les tableaux `states` et `lower` suivent les paires locales
(0,1),(1,2),(0,2),dans le groupe `actors`.

Correction du schéma et du vérificateur :trois catégories,cas asymétrique
rouge avant/vert après,lecture des traces avec ordre explicite,CRC/SHA et
ledgers Windows/Linux/Git. Les données natives sont inchangées ;aucune
nouvelle qualification de comportement ni campagne native répétée.
