# Référence minimale de composition CBS — 9 octobre 2026

PLAN-001 / ARCH-001, depuis `6e1f33ce`. La référence de test implémente le port
`CbsDomainComposition` avec le seul domaine fini d'options. Elle réutilise le
moteur, ses modes exact/borné, l'ordre de sélection des conflits, l'objectif,
les départs, l'occupation, les contacts continus et les budgets de production.
Elle n'intègre aucun solveur parallèle, mode public ou algorithme en Java.
La composition relative reste celle de production, sans nouveau guidage.

Cette référence n'est pas un oracle indépendant du moteur. L'oracle existant
énumère les **125 / 1 000 / 8 000** affectations possibles pour trois agents,
avec une, deux ou quatre routes et cinq départs. Il vérifie les segments balayés
directement, sans indices spatiaux ni moteur CBS. Ses rayons viennent désormais
des corps fournis : les anciens cas à 0,125 restent identiques, et la variation
d'échelle/gabarit utilise son rayon réel. Son objectif est calculé séparément
des coûts sélectionnés par la recherche.

**3 456 comparaisons**, soit 6 912 recherches : 96 catalogues historiques par
largeur, quatre variantes et trois configurations (exact, borné 1,25, borné 2).
Variantes : entrée originale, ordre des agents/routes inversé, rotation et
translation rigides, échelle/gabarit moitié avec horloge déplacée à −4.
Les départs impossibles/canWait et les cas simultanés restent contraints.
3 240 paires sont faisables, 216 épuisent le domaine ; toutes respectent
faisabilité, sécurité physique et garantie d'objectif indépendante.
Les feuilles exactes donnent le même optimum ; les modes bornés peuvent choisir
des coûts différents dans leur garantie. Plafonds inchangés : 1 M contrôles,
4 096 admissions et 64 Mio, quantum 0,5 et horizon fini de quatre ticks.

## Mesures et décision

Les métriques de chaque recherche sont conservées dans [comparison.csv](comparison.csv),
avec [agrégats et hash LF](summary.json). Elles incluent la préparation des indices
et les caches communs ; inputs empruntés, copie du reçu et métadonnées système
sont exclus comme dans le contrat PMR. Aucune durée CPU/RSS n'est mesurée.

| Mesure sur ces catalogues finis | Minimal | Relatif actuel |
| --- | ---: | ---: |
| Contrôles cumulés | 552 921 | 1 160 426 |
| Admissions cumulées | 13 332 | 16 169 |
| Plus grand pic admis | 400 777 octets | 649 672 octets |

Le relatif paie plus de contrôles dans 3 320 cas, moins dans 136 ; son pic mémoire
est supérieur dans les 3 456. Les bornes diminuent les admissions agrégées à une
route, mais pas à deux/quatre routes dans ce corpus. Une borne plus forte ne
garantit donc ni moins de travail total ni moins de stockage pour cette composition.
Ces mesures n'établissent pas le meilleur domaine pour les grands catalogues.

![Contrôles moyens et pics par groupe](comparison.png)

Gris : options seules ; bleu : domaine relatif/bornes. Chaque groupe contient 384
paires ; axe gauche = contrôles moyens, axe droit = plus grand pic PMR du groupe.
Échelles communes aux deux compositions dans chaque panneau. Figure générée
depuis les sorties natives par `tools/visualization/render_cbs_composition.py`
et inspectée ; elle inclut les succès et les épuisements.

La lecture des propriétaires identifie des coûts fixes à examiner :
`ReservationConflictCache` dimensionne son tableau à partir des plafonds avant
utilisation ; le domaine relatif ajoute son tableau de contacts et le pool de
certificats de paires. Le [pool](../../../../native/internal/rgn/motion/control/cbs/pairs/pair_estimate_slots.h)
alloue sa capacité au premier calcul. Le poids de chaque service n'est pas encore
isolé par ablation ; aucune causalité CPU ni suppression sûre n'est revendiquée.

**Prochaine action** : caractériser l'admission/dimensionnement de ces caches et
les services effectivement utilisés, puis comparer les compositions sur les
catalogues historiques plus grands avant sélection ou retrait en production.
Partager le mécanisme de stockage sous contrat, garder les quotas et refus ;
ne pas ajouter de seuil par fixture ou activer les anciens prototypes spéculatifs.

## Quatre catégories retenues

1. **Compositions et oracle** : 3 456 paires sous port commun, objectifs exacts
   et bornés, sécurité continue, ordre/transformations/corps/horloge.
2. **Ressources et refus** : 24 recherches forcées en refus (nœuds, travail,
   mémoire, annulation ; deux compositions et trois largeurs). Aucun refus
   assimilé à `noPath`, aucune option partielle, toutes les leases partagées
   libérées ; admissions/pics sous plafonds pour tous les cas.
3. **Rejeux historiques et externes** : `cbs-bounds` **19/19**, y compris les
   256 anciens catalogues par largeur et les consommateurs Studio ; `cbs-scale`
   **22/22**, Recast Dungeon/Undulating, éditions et deux directions.
4. **Architecture/outillage** : GCC13 Release strict ; revue Clang22 de la
   fixture et de l'oracle, complexité cognitive au seuil 17. Les trois diagnostics
   initiaux sont corrigés, sans assouplir le lint ; annotation de seed historique
   déterministe conservée pour le corpus. Garde des frontières et six fautes
   injectées ; six tests du sélecteur de développement. Figure inspectée.

[Commandes et verdicts](validation.json), [revue](review.log),
[revue initiale refusée](review-before.log). Ground/Avoidance activés, Vulkan
désactivé. Production native/C/Java inchangée depuis `6e1f33ce` : les 38 consommateurs
et Java/publication du [lot de composition](../cbs-domain-composition-20261009/README.md)
gardent leur preuve datée ; aucun nouveau passage Java n'est annoncé ici.

Les huit grands exacts historiquement refusés restent ouverts. Cette campagne
de petits catalogues n'établit ni progrès universel, ni routes absentes du
catalogue, ni cohérence globale GUI/monde hôte, ni qualification multi-plateforme
ou mémoire transversale. Aucun ticket clos ni performance de production modifiée.
