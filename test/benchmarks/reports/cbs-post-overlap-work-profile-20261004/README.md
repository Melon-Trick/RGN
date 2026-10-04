# CBS : charges après réduction et compaction

PLAN-001, **4 octobre 2026**, HEAD `40778e0b`. Dix replays instrumentés
reproduisent exactement tous les champs non temporels de la production après
réduction de plages et cache compact. Chaque charge admise porte son appelant
réel via source_location ; les sommes couvrent chaque preview sans crédit
ni requête supplémentaire. Map locale au thread hors PMR : aucune mesure CPU,
mémoire globale ou conformité architecturale globale. Pas de preview imbriqué
dans ce périmètre.

## Cinq catégories retenues

1. **Admission** : 24 cas réels, quotas 0/1/3, compteur préexistant, deadline,
   annulation configurée/entrante, host refusant ou levant une exception avant
   ou après un succès. Un cas à deux threads, 50 ledgers exacts ; unité refusée
   jamais attribuée, ordre des callbacks et reset conservés.
2. **Quatre originaux** : les deux 12 arrivent, les deux 24 sont refusés ;
   routes, coûts, arrivées, travail, états, scratch, sécurité et artefacts
   identiques aux sorties finales non instrumentées du
   [lot intégré](../cbs-overlap-compact-20261004/README.md).
3. **Six variantes** : ordre, repère et corps/vitesses mixtes, deux directions,
   tous les champs non temporels exacts. Huit 24 restent au million de
   contrôles et zéro arrivée ; agents immobiles sûrs ne prouvent pas le progrès.
4. **Architecture/isolation** : un seul objet CBS instrumenté, aucun mode,
   algorithme, objectif, quota ou stockage natif changé. Sources facturées
   figées et égales à main ; bibliothèque et runner de production inchangés
   par SHA. Renderer partagé avec aliases de propriétaires, donnée brute
   conservant fichier et ligne. Réduction comptée dans la famille index.
5. **Conventions/outillage** : imports Java, identité RGN, IDE et diff vérifiés,
   figure inspectée. Scope tools daté du 4 octobre conservé : 142 exécutés,
   trois ignorés ; outils identiques, sans nouvelle campagne globale.
   Les scopes CBS 11/18 et coordination 35/Java/publication du lot intégré
   gardent leur date et leur périmètre, sans réexécution pour ce diagnostic.

| Scène | États admis | Comparaison + descentes | Part du travail |
| --- | ---: | ---: | ---: |
| catalog-12-volume-False | 907 | 200945 | 28.53 % |
| catalog-12-volume-True | 53 | 68922 | 42.03 % |
| catalog-24-volume-False | 371 | 278967 | 27.90 % |
| catalog-24-volume-True | 198 | 446339 | 44.63 % |
| catalog-24-volume-False-mixed | 558 | 134894 | 13.49 % |
| catalog-24-volume-False-order | 369 | 286386 | 28.64 % |
| catalog-24-volume-False-transform | 361 | 301241 | 30.12 % |
| catalog-24-volume-True-mixed | 435 | 207532 | 20.75 % |
| catalog-24-volume-True-order | 214 | 431316 | 43.13 % |
| catalog-24-volume-True-transform | 234 | 416873 | 41.69 % |

Le total inclut **ReservationTrajectoryIndex::compare, ligne 212**, et toutes
les descentes payées d’**overlap_window.h**, lignes 15/18. Prendre seulement
compare ferait disparaître artificiellement le travail déplacé vers la
réduction. Sur les originaux 24 : **278 967 / 446 339**, soit
**27,90 % / 44,63 %**. L’attribution précédente à 301 394/473 973 décrivait
HEAD 8efaeb19 ; les chemins explorés et états admis diffèrent désormais.
Cela caractérise des charges, pas un gain CPU ni un comparatif à travail fixe.
Builders, recherches de segments, enrichissements, contraintes et bornes
restent distincts dans les données exactes.

![Charges et états admis](work-charges.png)

Bleu : index/certificats/réduction ; violet : contraintes/temps ; orange :
cache relatif ; gris : bornes/minima/sélection ; vert : autres contrôles.
En bas, vert arrivé, rouge quota ; mêmes axes. La transformation ne certifie
pas l’invariance du catalogue discret.

Prochaine unité : isoler le calcul conservateur du premier tick de départ
dans le propriétaire partagé priorité/CBS sous contrat pur, conserver
énumération, ordre d’objectif et callbacks facturés, puis rejouer les domaines
finis et consommateurs. Kernel départ actuel 38 : aucune amélioration
fonctionnelle ou de vitesse présumée. PLAN-001 et ARCH-001 restent ouverts.

Linux x86_64, Clang22.1.8 Release/libstdc++13, JDK25, CPU ; mêmes options,
WSL c738208ce6e18a2b83eb3d1b52e892d73479ad5f, physique not_simulated.
Rejouer les producteurs sur 40778e0b et les scènes finales retenues.
[evidence.zip](evidence.zip) : **103 entrées**,
**1180458 octets**, SHA-256 `786783352392ecd6879cdc08021392c5fea7b41715cb2697df3939d52b14410e` ; ZIP relu.
[Manifest](manifest.json), [mesures](measurements.json), [gardes](guards.json).
