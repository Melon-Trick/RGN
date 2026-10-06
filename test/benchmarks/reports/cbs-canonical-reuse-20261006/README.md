# Réemploi canonique CBS et intervalles observés

PLAN-001 / ARCH-001, **6 octobre 2026**. Sources natives de `bdb0791c`,
identiques au lot `35cd5573`. Deux bibliothèques privées, production inchangée.
Clang22 / Linux x86_64 / Release CPU, mêmes scènes et quotas. Les trois cas24
ci-dessous appartiennent aux huit grands refus suivis ; les autres catalogues24
ne sont pas déclarés en échec. Aucun ticket clos ni qualification globale.

## Décision et ressources

Le prototype remplace les deux buffers PMR d'historique par **16 indices de
slots sur la pile**. Il consulte le cache canonique propriétaire existant,
sans copie persistante de certificat ni snapshot PMR supplémentaire. Chaque
lecture de payload est facturée avant l'accès ; l'identité et le coût actuels
sont copiés ensemble. Une éviction peut changer cette identité : l'ancien
index ne conserve aucune preuve sur son ancienne requête.

Un minimum complet reste valide dans le même monde, fenêtre et objectif,
même si un pli ultérieur normalise ses routes. Le consommateur vérifie de
nouveau identité, complétude, départs nuls et inclusion des masques. Le cache
est emprunté au domaine ; root et propriétaire étrangers refusent le réemploi.
Les résultats partiels ne deviennent jamais `noPath`. La provenance du premier
scalaire contenu dans une entrée agrégée est distincte de sa complétude propre.

Le prototype passe ses contrats mais **reste refusé pour activation** : moins
d'états ne compense pas son coût de préparation et l'ordre d'exploration modifié.

| Volume | États production → essai | Contrôles production → essai | Scratch PMR production → essai, octets | Résultat |
| --- | ---: | ---: | ---: | --- |
| 12 aller | 817 → 670 | 690750 → 831249 | 3133452 → 3066644 | 12 arrivées, +140499 contrôles |
| 12 retour | 53 → 51 | 163975 → 166256 | 2794460 → 2794756 | 12 arrivées, +2281 contrôles / +296 octets |
| 24 aller | 369 → 237 | 1000000 → 1000000 | 5307344 → 5210176 | Quota, aucune arrivée |
| 24 retour | 191 → 154 | 1000000 → 1000000 | 5203528 → 5174472 | Quota, aucune arrivée |
| 24 aller, repère transformé | 339 → 220 | 1000000 → 1000000 | 5209848 → 5119144 | Quota, aucune arrivée |

21205 lectures complètes, 240 préparations réellement renforcées et
478/1334 appels de raffinement évités par le filtre de couverture existant.
`graph_calls` compte les appels de stratégie, pas nécessairement un solveur
d'affectation effectivement lancé. Les 12382 notifications de minima ne
relisent aucun payload. Ces comptes mesurent le travail facturé, pas le CPU.
Un écart nul au million exprime deux refus, pas une égalité de performance.

![Écarts de ressources](resources.png)

Vert : baisse ou égalité ; rouge : hausse refusée. Même échelle pour les cinq
scènes de chaque panneau. La baisse du scratch est une observation sur des
préfixes différents, pas la preuve d'un pic moindre sur une résolution complète.

## Cinq catégories retenues

1. **Conversion et preuve numérique** : 192 combinaisons sur les layouts56/64,
   zéro signé, coût / noPath, résultat complet / partiel ; départs temporels,
   trois provenances scalaires embarquées, route64 et masque vide refusés.
   Plancher de sous-ensemble14, priorité dominante conservée, hors inclusion6,
   noPath seulement sur inclusion. Ancien filtre : 17496 matrices,
   419904 permutations cycliques et9216 permutations-échelles dyadiques.
2. **Propriété et admission** : froid sans allocation, une unité avant chaque
   copie, lecture hors extent facturée ; quota avant accès, capacités0/1/2/16,
   renouvellement, alias vers une autre identité puis payload partiel,
   propriétaire étranger / root remis à zéro ; index non copiable, taille<512.
   La fixture à deux propriétaires utilise400000 octets pour leurs deux pools,
   après son premier `bad_alloc` à200000. Aucun seuil de production relevé.
3. **Architecture et plateformes** : contrats source / stockage / minimum /
   domaine / composition distincts, kernels unaires et graphes existants
   injectés ; absence de buffers payload supplémentaires et de branche de
   scène. Clang, GCC13 Linux/Windows, ASan/UBSan, contrôles actifs sous NDEBUG.
   Quatre unités Clang-tidy strictes ; complexité maximale≤17. Imports manquants
   et fixture `storage28` refusés conservés, conversion extraite puis requalifiée.
4. **Anciens consommateurs et Studio headless** : 21 tests CBS/Recast provenant
   de12 objets consommateurs réellement reliés au candidat, commandes et
   propriétés CTest conservées. Cinq anciens replays avec scènes et corps
   balayés ; deux12 passent, trois24 refusés conservés. Aucun nouveau test GUI,
   Gradle, corpus global ou comparatif temporel pour un essai non activé ; leur
   qualification antérieure reste datée dans son rapport.
5. **Observation structurelle distincte** : wrapper du producteur physique
   sous contrat readonly, producteurs/observateurs possédés et substituables,
   I/O séparée.160 domaines /356 contrôles identiques et dix préfixes quota /
   annulation ; aucune publication partielle. Clang/GCC/Windows/sanitizers et
   revue stricte. Cinq replays de cette autre bibliothèque conservent exactement
   tous les champs non temporels de production, y compris travail et scratch.
   Les sorties stderr rendent les temps de cette observation non qualifiés.

## Ce que permettent les intervalles déjà calculés

L'analyse se fait **hors moteur sur des copies diagnostiques**, sans décision
de navigation ni requête physique supplémentaire. Elle remet l'historique à
zéro à chaque root. Pour une paire et ses masques courants, elle recherche une
composante unsafe contenant la différence de départs pour chaque produit de
routes, puis intersecte ces composantes. Les paires absentes restent inconnues.

| Volume | Partitions ambiguës | Paires de routes requises / déjà certifiées au moment du split | Couverture complète |
| --- | ---: | ---: | ---: |
| 12 aller | 279 | 1837 / 319 | 0 |
| 12 retour | 23 | 200 / 0 | 0 |
| 24 aller | 140 | 643 / 155 | 0 |
| 24 retour | 68 | 427 / 27 | 0 |
| 24 aller, repère transformé | 129 | 630 / 107 | 2 |

Ces deux possibilités utilisent l'historique complet hors moteur : elles ne
prouvent pas la disponibilité dans un cache de production borné. Les bandes
du profil proviennent des splits temporels ; les exclusions radiales du matcher
certifient d'autres informations et ne sont pas assimilées à ces bandes.
L'inconnu ne prouve donc pas une incompatibilité impossible à certifier.

Les [auteurs de CCBS+DK, §4.2–4.3](https://arxiv.org/pdf/2312.16106)
exigent des contraintes fondées sur les intervalles ; élargir un groupe à partir
de contacts ponctuels peut conserver les conflits ou exclure une solution.
RGN fixe actuellement les routes avant ses contraintes temporelles. Un
regroupement toutes routes demanderait une certification supplémentaire et
une propagation compatible avec des choix de routes variables, pas une copie
des règles de grille. [Diagnostic et autres références](../../../../docs/cbs_research_diagnosis.md).

La suite examine la rétention du cache relatif à capacité constante, pour
réduire les requêtes physiques répétées avant de payer de nouvelles bandes.
Tout essai doit conserver l'oracle, l'admission des hits, les identités complètes,
les quotas et les anciens consommateurs. Les huit refus24 restent ouverts.

## Preuves et rejeu

[Résumé et reçus](summary.json), [manifeste](manifest.json),
[archive](evidence.zip).290 entrées /4616859 octets, CRC et chaque SHA256
vérifiés. Sources, commandes, refus initiaux, fixtures, journaux, scènes et
preuves d'identité des1494 entrées natives sont conservés ; aucun binaire
généré n'est versionné. Les chemins Linux de validation sont documentés dans
les producteurs archivés et leurs `/tmp` restaurés avant les campagnes.

`cbs_canonical_reuse.py` : `repair`, `build`, `contracts-complete`,
`review-final`, `replay`, `consumers`, `export-windows-complete`.
`cbs_route_band_profile.py` : `build`, `contracts`, `review`, `replay`,
`analyse`, `export-windows`. Les producteurs refusent un répertoire neuf
déjà présent pour éviter de remplacer une preuve. Restaurer les overlays et
la référence déclarée, puis utiliser leurs commandes conservées ; le mode
`repair` concerne uniquement le premier état refusé du prototype.
