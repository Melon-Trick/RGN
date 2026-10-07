# CBS : guidages de conflits partiels et complets refusés

PLAN-001 / ARCH-001, **7 octobre 2026**, sources de production `78fc4abe`
inchangées ;suivi de référence `56e17e15`.

## Résultat et décision

Les préférences basse/haute/milieu de l'intervalle courant et le nombre complet
de conflits payé conservent les deux arrivées12 mais ne débloquent aucun des
trois retours24 :standard, ordre inversé, repère transformé. **20 replays au
facteur1,25**, sécurité physique vérifiée ;12 refus24 au million. Le relevé
complet rejoué sur les trois retours aux facteurs1,5 et2 donne encore **six
refus sûrs au même quota**. Ces refus ne prouvent pas l'impossibilité physique.

Le relevé complet ramène le travail12 aller220537→150488 et retour273689→170438,
par rapport au guidage de coût livré au même facteur1,25. Cela ne démontre ni
gain CPU ni efficacité générale. Bas observé augmente le pic PMR des retours
ordre/repère de840 octets ;milieu augmente le retour standard de78048 octets.
Les seuils initiaux ne sont ni assouplis ni remplacés par un nombre de nœuds.
Le prototype ajoute8 octets par nœud, y compris aux modes qui n'en ont pas
besoin :Option88→96, relatif104→112. **Aucun guidage intégré.** Une éventuelle
famille future doit sélectionner son état typé à la composition, laisser vide
le profil exact et conserver un seul moteur/domaines/kernels.

Le nombre de paires conflictuelles n'est pas une distance de recherche fiable
dans ces observations :même complet, il ne débloque pas ces retours. Le problème
ne se réduit donc pas aux paires inconnues. Prochaine action :observer les
planchers/objectifs, erreurs parent-enfant et types de partitions sur les retours
sous contrats de valeur, puis comparer une sélection estimée au guidage de coût.
Ne pas apprendre une distance depuis des comptes incomplets, ni activer des
règles de scène. Les garanties d'[EECBS](https://ojs.aaai.org/index.php/AAAI/article/view/17466)
reposent sur des estimations apprises et EES ;ces quatre préférences isolées
n'en sont pas une implémentation. Aucun solver externe comparé à RGN.

## Contrats, architecture et cinq catégories

1. Donnée et trois politiques de score dans leurs fichiers ;concept explicite,
   valeur immuable conflit/inconnu, ordre complet score/coût/plancher/série,
   jamais de fallback dépendant simultanément des deux nœuds.129 dimensions,
   invalidation/contradiction/capacité/interruptions et46656 triples par politique.
   Compacité4 octets de valeur, alignement ajoutant8 au nœud ;pas dans la clé.
2. Capture déjà payée au snapshot courant ;unknown conservé et options modifiées
   invalidées. Le quatrième essai compose une complétion séparée :chaque paire
   manquante passe par le port original géométrie/cache/annulation/travail.
   Normalisation redémarre la capture au snapshot final ;absence/interruption
   ne publient rien. Six frontières ajoutées :lectures facturées, quota pendant
   complétion, métadonnées non publiées, normalisation, unsupported129 et port nul.
3. Par préférence et compilation :768 graphes appariés/1536 recherches/393216
   combinaisons d'oracle indépendant, trois échelles, exact1 et borné1/1,25/2 ;
   chaque résultat est faisable et respecte son objectif annoncé. Le domaine
   de test appelle toutes les paires pour exercer réellement les métadonnées ;
   première fixture sans ces observations conservée comme scope supersédé.
   Clang/GCC Linux, GCC13 Windows, ASan/UBSan et NDEBUG strict passent.
4. Quatre unités natives privées réellement compilées, tous headers propriétaires
   inclus dans le filtre :revue stricte passante, maximum12/seuil17 inchangé.
   Moteur, domaines, admission, facteur admissible, déduplication, rétention et
   publication partagés. Deux premiers refus d'assertions de l'ancienne fixture
   passive, copie Windows incomplète et filtre de revue supersédé conservés ;
   correction de l'issue d'interruption du diagnostic avant le binaire retenu.
5. 20 catalogues physiques bornés1,25 et six variantes1,5/2, paramètres consommés,
   oracles de corps balayés, ressources et refus explicites contrôlés. Image
   générée par tools/visualization depuis ces métriques natives puis inspectée :
   bleu=arrivée vérifiée, rouge=refus au quota, axes communs. Production source64,
   bibliothèque et headless identiques au [lot public](../cbs-bounded-public-20261007/README.md),
   conservant ses CBS15/Recast18/coordination36/Java/Studio et comparatifs par SHA.
   Aucun rejeu complet Recast/ancien consommateur/timing de ces guidages privés ;
   aucun transport ABI/Java/Studio publié. CPU/stack/I/O privés non qualifiés.

![Travail et arrivées, quatre préférences privées](comparaison.png)

## Mesures au facteur1,25

ΔPMR compare le pic de recherche natif à la production au même facteur ;il
n'inclut pas la capture6224 octets stack ni l'I/O privé. Un refus peut consommer
moins de mémoire en explorant moins d'états, sans devenir une solution.

| Préférence | Catalogue | Contrôles | États admis | ΔPMR octets | Arrivées |
| --- | --- | ---: | ---: | ---: | ---: |
| lower | catalog-12-volume-False | 191352 | 59 | -3688 | 12 |
| lower | catalog-12-volume-True | 249746 | 60 | -3728 | 12 |
| lower | catalog-24-volume-True | 1000000 | 136 | -20968 | 0 |
| lower | catalog-24-volume-True-order | 1000000 | 191 | +840 | 0 |
| lower | catalog-24-volume-True-transform | 1000000 | 191 | +840 | 0 |
| upper | catalog-12-volume-False | 191352 | 59 | -3688 | 12 |
| upper | catalog-12-volume-True | 247702 | 57 | -5016 | 12 |
| upper | catalog-24-volume-True | 1000000 | 139 | -19992 | 0 |
| upper | catalog-24-volume-True-order | 1000000 | 172 | -18816 | 0 |
| upper | catalog-24-volume-True-transform | 1000000 | 127 | -63168 | 0 |
| midpoint | catalog-12-volume-False | 191352 | 59 | -3688 | 12 |
| midpoint | catalog-12-volume-True | 247702 | 57 | -5016 | 12 |
| midpoint | catalog-24-volume-True | 1000000 | 260 | +78048 | 0 |
| midpoint | catalog-24-volume-True-order | 1000000 | 168 | -27504 | 0 |
| midpoint | catalog-24-volume-True-transform | 1000000 | 135 | -62032 | 0 |
| complete | catalog-12-volume-False | 150488 | 43 | -10048 | 12 |
| complete | catalog-12-volume-True | 170438 | 50 | -8296 | 12 |
| complete | catalog-24-volume-True | 1000000 | 133 | -20488 | 0 |
| complete | catalog-24-volume-True-order | 1000000 | 165 | -25560 | 0 |
| complete | catalog-24-volume-True-transform | 1000000 | 165 | -25560 | 0 |

## Intégrité et reproduction

Archive des overlays, sources SHA, fixtures, producteurs, commandes/logs, scènes,
rapports, garde d'identité, revue et refus supersédés. Les macros0/1/2/3 sélectionnent
seulement ces binaires privés ;aucune identité publique ajoutée. Chaque essai
substitue l'unique objet CBS dans une copie de la bibliothèque de référence,
sans reconstruire ni muter les binaires livrés. Les consommateurs utilisent
uniquement l'API publique, jamais ces types internes de layout différent.
Rapports live Linux/tmp, artefacts terminés copiés au dépôt. Manifest SHA par
entrée et archive, CRC/SHA revérifiés Linux/Windows. Aucun ticket clôturé.
