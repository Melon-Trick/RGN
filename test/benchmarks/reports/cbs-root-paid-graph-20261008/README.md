# CBS : graphe payé à la même racine, marge du triplet nulle

PLAN-001 / ARCH-001, 8 octobre 2026, produit `e803529f`.

**Conserver tous les liens croisés ne suffit pas : le triplet choisi n'apporte
aucune borne supplémentaire sur les six racines mesurées.** Douze modèles
entiers, paires seules et paires plus groupe, ont des certificats bas et haut
égaux à la borne déjà livrée. Cela prouve l'optimum du modèle de contraintes
connues, jamais la faisabilité d'un chemin physique. Prototype non activé.

## Cinq catégories de validation

1. **Capture et anciens contrats.** Deux configurations sur Clang22, GCC13
   Linux/Windows, ASan/UBSan et NDEBUG : huit builds. Par build, 4608 graphes
   (64×24 permutations×3 échelles), comparés indépendamment ; 29 frontières
   de métadonnées, interruptions, ressources, capacités et entrées non supportées.
   Les séries précédentes 294912/144/86016 et deux fois18432, route63 et
   768/288/393216 restent vertes. Neuf configurations et cinq factories privées.
2. **Architecture et rouge/vert.** Contrat explicite de capture à la racine,
   conversion d'objectif et classificateur existants réutilisés ; lecture,
   orchestration, rapport et solveur numérique séparés. Graphe et preuves du
   groupe sont deux capacités optionnelles indépendantes : quatre compositions
   vérifiées. La première composition les couplait ; variante rejetée conservée
   puis réparée avant les builds finaux. Scratch PMR local, admissions avant
   allocations/coûts/lectures, interruptions et exceptions propagées. Aucun
   nouveau solve de paire ni borne publiée par la capture. Le mutant qui
   transforme une preuve inconnue en complète compile puis échoue. Strict
   des deux configurations ≤17 et consommateur natif passent sans suppression.
3. **Dix-huit rejeux physiques.** Six contrôles, six sélections historiques et
   six captures. Deux12 arrivent, quatre24 restent au plafond dans chaque série.
   Contrôles et sélections historiques reproduisent les métriques hors temps.
   Sécurité et caps1000000 contrôles/4096 nœuds/64MiB conservés. Capture :146
   contrôles supplémentaires pour12,578 pour24 ;un nœud de moins à l'aller24
   au plafond,aucun gain d'arrivée. Un paquet alloué avant les locks,émis après
   leur libération :50320 octets de valeurs/bitset,aucune perte. Ce compte
   exclut l'en-tête/overhead d'allocation et ne qualifie pas la mémoire totale.
4. **Certificats exacts hors ligne.** 512 modèles paires/triplet contre
   énumération entière indépendante ;90 permutations/échelles/étendues3–4,
   huit entrées invalides et quatre propositions non supportées. Dual surchargé
   réparé et revérifié ;128 contrats historiques et neuf grandes cliques
   conservés. SciPy/HiGHS propose seulement :charges duales entières,objectif
   rationnel,primal entier réalisable et encadrement sont vérifiés séparément.
   Six graphes complets de la même racine :66 ou276 paires lues,6 ou12
   positives,toutes disjointes ;preuves inconnues sans inégalité. Les unaires,
   objectifs,IDs,compteurs et preuves du groupe sont joints au même snapshot.
   Douze encadrements égaux à la borne livrée :marge minimale/maximale zéro.
   Conversion aller-retour des doubles imprimés vérifiée sur la grille fine ;
   traiter le texte décimal comme objectif exact provoquait un refus conservé.
5. **Provenance et image.** 53 sources finales identiques aux copies compilées,
   référence Linux2c63cb3 vérifiée,headers main après les privés. Delta contre
   le prototype précédent,logs/refus/producteurs,ledgers Windows/Git et CRC/SHA
   conservés. Figure du framework avec échelle commune inspectée.

| Cas | Capture payée | Surcoût conjoint, unités | Optimum du modèle connu, unités | Marge utile |
| --- | ---: | ---: | ---: | ---: |
| 12 aller | 146 | 232644074 | 1458499387 | 0 |
| 12 retour | 146 | 277383319 | 1547977877 | 0 |
| 24 aller | 578 | 340018262 | 1574821424 | 0 |
| 24 retour | 578 | 572662336 | 2254857948 | 0 |
| 24 ordre | 578 | 572662336 | 2254857948 | 0 |
| 24 repère | 578 | 572662336 | 2326440740 | 0 |

Les unités appartiennent à la grille d'objectif capturée ;les grands cas
utilisent1/536870912 seconde d'objectif. Le modèle porte sur le surcoût
au-dessus des unaires, pas sur la durée totale ni le temps de calcul.

![Capture à la racine](root-graph-comparison.png)

Bleu :arrivée vérifiée ;rouge :refus au quota. Barres :comptes natifs totaux,
avec échelle commune. Aucun verdict CPU ou optimalité physique globale.

## Décision et suite

Ne pas ajouter un agrégateur coûteux pour ce triplet : même l'optimum du
modèle connu ne dépasserait pas la borne existante. À l'aller24, les paires
(0,2) et (1,3) ont des surcoûts125269886 et214748376 ;leur somme égale
exactement340018262, le surcoût conjoint du groupe(0,1,2). Le primal entier
répartit ces coûts sur0 et1 et satisfait simultanément le triplet et les
paires externes. Tous les certificats conservés confirment cette explication.

Prochaine action : tester une projection qui conserve les deux membres de
plusieurs dépendances payées en contact,derrière un contrat d'étendue explicite
et le kernel commun. Sélection dérivée du graphe/contacts, jamais d'IDs de
fixture ;comparer son surcoût à l'optimum du modèle connu avant activation.
Aucun solve gratuit,double comptage,crédit ou quota augmenté.

Les [heuristiques WDG](https://www.ijcai.org/proceedings/2019/0063.pdf),§3–6,
motivent les contraintes de dépendance payées ;le modèle à groupe additionnel
et le diagnostic ci-dessus sont des résultats RGN. Aucun gain publié transféré.
Différences parentes/masques non canoniques non supportés. Quatre autres grands
cas,Recast,Java,GUI et timings contrôlés non rejoués. ABI1.122,Node88/104 et
entrées64/56 inchangés. Exact large conserve huit refus ;borné1,25 conserve
ses arrivées datées. Aucun ticket clos ni qualification globale.
[Relevé précédent](../cbs-paid-contact-group-20261008/README.md).

Schémas :`RGNROOT_PAIR` suit les IDs canoniques explicites du graphe ;les
tableaux des preuves du groupe suivent(0,1),(1,2),(0,2) dans `actors`.
Sources,delta,producteurs,scènes et refus dans evidence.zip ;binaires privés
sous build avec SHA. Aucun seuil ni ancien test supprimé.
