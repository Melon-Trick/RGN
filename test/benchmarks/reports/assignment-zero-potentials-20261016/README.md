# Affectation : retirer les mises à jour de potentiel nulles

PLAN-001 / ARCH-001, **15–16 octobre 2026**, référence
`509f1a0db6a6c132638a39525183caed0ac045c1`. Windows GCC 13 et Linux WSL x86_64,
Release. **Le coût diminue ; aucun nouveau cas Ground de la matrice n’est résolu.**

Le kernel hongrois parcourait toutes les colonnes pour ajouter ou soustraire
zéro aux potentiels. Chaque colonne consommait aussi un contrôle de travail et
d’échéance. Le protocole statique `AssignmentPotentialWork` est indépendant du
départage : la préférence libre utilisée par CBS omet cette boucle vide et garde
un checkpoint avant l’augmentation. Le protocole par défaut conserve toutes les
traces historiques, notamment celles des formations.

Le contrat existant impose un workspace frais, initialisé à zéro. Chaque mise
à jour non nulle vérifie la finitude des potentiels ; une mise à jour nulle ne
change ni valeur ni ordre de sélection. Les lectures de coûts restent identiques.
L’annulation peut toujours interrompre le pas avant publication de l’augmentation.
Il ne s’agit pas d’espacer arbitrairement les contrôles d’un travail effectué.

Un seul kernel reste derrière les contrats domaine/politique et départage ;
la composition CBS possède la politique sélectionnée. Aucun fichier de production,
allocation, réglage, mode public, défaut, seuil ou changement d’ABI 1.126 ajouté.
Les six buffers query-local et leur ownership PMR restent identiques.

## Quatre catégories vérifiées

| Catégorie | Résultat | Limite |
| --- | --- | --- |
| Calcul, ressources et interruption | Régression rouge avant, verte après ; 3 072 comparaisons de workspace et de lectures, oracle par permutations, six formes, quatre échelles binary64, quatre familles, 32 graines ; 3 840 traces historiques conservées ; cinq limites d’annulation, tests PMR historiques ; ASan/UBSan GCC 13 et Clang 22 passent | Ensemble fini de cas, dont domaines vides, arêtes interdites et sous-normales ; garanties numériques du consommateur conservées |
| Consommateurs | **77/77 contrats**, dont **13 Studio**, catalogue **24/24**, 19 replays de sous-régions et 20 replays de cadence ; Recast Dungeon/Undulating édités dans les deux directions, C++/C/Java FFM et publication locale passent | Sélection sur 417 enregistrés ; le précédent passage de tous les 110 tests Studio reste daté du 15 octobre ; aucune qualification GUI interactive |
| Ground et livraison bornée | **216 audits** référence/candidat ; 40/54 avec l’ancienne fenêtre, 42/54 avec la fenêtre explicite de 5 s, aucun succès perdu ; **82 plans identiques** hors durées et travail catalogue ; huit catalogues bornés à 24, **192 arrivées sûres**, passent | Les groupes arrêtés ne sont pas des arrivées ; cette campagne ne rejoue pas les anciens cas réactifs/capsules |
| Coûts et architecture | **21/21 anciens contrats et comparatifs temporels**, deux comparatifs Ground contrôlés, quatre profils avant et quatre après ; Clang 22 strict sur l’unité framework et ses headers ; complexité kernel ≤11, nouvelle fixture ≤6 | Une seule unité statique ciblée, aucune conformité globale du projet déduite ; aucune accélération universelle revendiquée |

Les 21 contrats CBS ciblés précèdent la qualification élargie et sont inclus
dans sa sélection ; ils ne sont pas additionnés aux 77. Les baselines, charges,
timeouts et défauts numériques restent inchangés, notamment le baseline164.
Sur les matrices constantes de 2/8/24/64 lignes, les contrôles passent de
12/144/1 200/8 320 à 8/80/624/4 224, avec le même départage.

## Mesure à seize agents

Passage Ground, fenêtre de départ **0,05 s × 100 = 5 s**, recherche explicitement
configurée à **5 s / 64 Mio**, facteur borné **1,25**, quotas de nœuds/travail
automatiques. Les autres sondes de la matrice gardent une recherche de **1 s**.
Ces configurations de test ne modifient aucun défaut produit.

| Mesure | Référence | Candidat |
| --- | ---: | ---: |
| Arrivées | 16 | 16 |
| Travail CBS | 25 806 504 | 23 881 944 (**−7,46 %**) |
| États admis | 14 613 | 14 613 |
| Recherche, octets | 15 576 328 | 15 576 328 |
| Préparation, octets | 2 769 024 | 2 769 024 |
| Médiane réservation, ms | 1 942,61 | 1 924,99 |
| Médiane processus complet, ms | 2 506,51 | 2 504,55 |

Huit triplets, un échauffement, contrôle référence/référence, plafond relatif
10 % et marge 5 ms : les contrôles interne et processus passent. Le gain observé
dans la réservation est **0,91 %**, modeste ; le gain de bout en bout est marginal.
Sur l’îlot à huit, la médiane réservation est 216,43→212,88 ms. Les champs
fonctionnels complets sont comparés par digest, après retrait des seuls champs
temporels et du compteur de travail catalogue ; les ressources sont gardées.
[Mesures et contrôles complets](summaries/controlled-final.json).

Les 20 autres entrées des benchmarks utilisent des binaires identiques, dont
`link-publication` partage l’exécutable multi-domaine. Seul `navigation-engine`
change. Tous les contrats et chronos sont néanmoins rejoués ; les anciens refus
et verdicts inconclusifs restent intacts dans leurs rapports datés.
[Benchmark historique complet](summaries/non-cbs-benchmarks.json).

## Profils et limites restantes

`cpu-clock:u`, **499 Hz**, piles DWARF 64 Kio : huit captures, **0 % de piles
inconnues**. Les quatre captures finales conservent arrivées/statuts et passent
l’audit de sécurité. Les échéances profilées peuvent modifier le nombre de
nœuds explorés ; ces captures servent à l’attribution, pas au comparatif de temps.

Dans les trois profils finaux à seize, la recherche représente 59,8–63,9 % du
CPU et la préparation hors recherche 31,2–36,9 %. Les horloges représentent
22,9–28,4 % du total, **déjà incluses dans les phases**. La file CBS reste
≤0,26 % : ces données ne motivent pas sa réécriture. Le profil court à huit a une
résolution plus limitée. [Avant](summaries/profiles.json),
[après](summaries/profiles-final.json), piles/flammes brutes dans les deux
archives `profiles-*.zip`. Les six images de traces/phases et les quatre flammes
finales ont été inspectées : [passage à seize](flames/candidate-16-doorway64-1s.svg),
[îlot](flames/candidate-16-island64-1s.svg),
[flux opposé](flames/candidate-16-counterflow64-1s.svg),
[îlot à huit](flames/candidate-8-island64-1s.svg).

À seize, les trois cas canoniques restent refusés sous recherche 1 s. Sous 5 s,
le passage arrive mais l’îlot et le flux opposé restent `timedOut` ; leurs rapports
sont conservés. Fenêtre historique : 11 `noPath`, trois `timedOut` ; fenêtre 5 s :
douze `timedOut`, par rôle. Aucun fallback ni augmentation de défaut n’est intégré.
Les anciens blocages réactifs, capsules et physiques hôte restent ouverts sous
PLAN-001 ; ARCH-001 reste partiel. Les huit grands optimums exacts restent hors
du [périmètre de livraison accepté](../../../../docs/cbs_delivery_scope.md).

## Provenance et rejeu

La première mesure finale du 15 octobre a été interrompue sans rapport complet ;
elle ne compte pas comme un passage. Le comparatif final complet est relancé le
16 octobre. Les archives conservent le rouge initial, les journaux de compilation,
JUnit/Gradle, configurations, scènes, rapports complets, captures et commandes.
Les références locales restent intactes ; SHA-256, CRC et lecture JSON vérifiés.
Les copies texte lisibles sont normalisées en LF et protégées contre la conversion
automatique au checkout ; les sorties brutes restent dans les archives.
[Identités](identity.json), [manifeste](manifest.json), [comparaison Ground](receipts/matrix-comparison.json).

Les recettes sont conservées dans `recipes/`. Elles utilisent les archives et
arbres Ninja épinglés sous `/home/riege` ; les rapports vivants WSL restent sous
`/tmp` puis sont copiés une fois terminés. Pour le périmètre Windows, remettre
`recipes/policy.json` sous `build/ground-departure-profile-20261015/policy.json`,
puis utiliser les commandes de `recipes/qualify.ps1` :

```powershell
python tools/test/development.py --scope zero-delta-qualification --policy build/ground-departure-profile-20261015/policy.json --build build/Windows/editor --configuration Release --jobs 2 --publication
```

![Travail et mémoire mesurés](images/work-memory.png)
![Phases CPU finales](images/profile-phases.png)
![Même arrivée à seize](images/16-doorway64-5s.png)
