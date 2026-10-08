# CBS : choisir un groupe par ses contacts croisés

8 octobre 2026 · PLAN-001 / ARCH-001 · composition privée, non activée.

Deux politiques du même contrat choisissent quatre participants appartenant
à deux dépendances disjointes déjà payées. La première garde le premier contact
canonique ; la nouvelle parcourt les candidats et maximise le nombre de contacts
croisés entre les deux paires. Un score nul décline la sélection ; les égalités
utilisent les membres canoniques. Le score est une opportunité, jamais une
preuve de coût, de cardinalité ou de faisabilité.

Les politiques réutilisent un parcours payé sous contrat de visiteur et le même
adaptateur de domaine : lecture/classification des preuves, géométrie, admission
et mapping des routes. Oracle relatif, orchestration, objectif, scratch PMR,
composition extérieure et diagnostic restent partagés. Chaque stratégie a son
unité propriétaire ; la composition centrale choisit la factory. Aucun solveur
copié, branche spécifique ajoutée aux consommateurs ou nouveau mode public.

## Cinq catégories de validation

1. **Sélection indépendante et anciens lots.** Chaque politique passe294 912
   combinaisons de graphes à quatre membres, permutations et trois échelles.
   Chaque parcours passe49 152 cas à cinq/six participants, six rotations et
   base de six arêtes ; ce corpus ne couvre pas tous les graphes à quinze arêtes.
   Le classement est comparé à une énumération indépendante des rôles, scores
   et membres. Une régression à six membres distingue un premier contact d'un
   groupe ultérieur plus couplé. Anciens optima/domaines/identités et bit63
   conservés, deux configurations sur Clang22/GCC13/Linux,
   ASan+UBSan/NDEBUG et GCC13/Windows : huit builds.
2. **Architecture, ownership et refus.** Contrats distincts de visite, sélection,
   adaptateur, solve, borne et observation. Huit combinaisons de capacités,
   seize métadonnées absentes/non positives, quatorze refus/interruption pour
   les deux factories, snapshots possédés et admission parent non copiable.
   Strict≤17 sur les deux compositions et revue native, sans suppression ni
   seuil relevé. Le mutant qui garde le premier groupe compile puis échoue
   sur l'oracle de classement. Aucun crédit, publication ou entrée empruntée
   ne s'échappe du scope ; les exceptions hôtes/budgets restent explicites.
3. **Catalogues physiques historiques.** Dix-huit replays : six contrôles et six
   projections de première sélection gardent leurs métriques hors temps,
   six classements nouveaux. Sécurité/corps balayés et endpoints vérifiés,
   exact/facteur1 et quotas originaux1 000 000 contrôles/4 096 nœuds/64MiB.
   Le binaire de contrôle conserve aussi exactement son empreinte précédente.
   Les trajectoires ne remplacent pas une simulation de physique hôte.
4. **Coût et certificats à la même racine.** Groupes complets joints aux graphes
   payés ; chaque primal et chaque dual sont revérifiés en entiers exacts.
   La proposition numérique n'est jamais un certificat. Les contrats
   mathématiques précédents sont hérités par identité exacte de leurs quatre
   sources :640 modèles à quatre membres/72 variations, anciens512/90 et
   frontières. Ils ne sont pas réannoncés comme une nouvelle exécution.
   Le primal du modèle auxiliaire ne prouve pas un chemin physique. Les refus
   de projection restent non certifiés. Capture146/578 contrôles et paquets
   de valeurs50 320+1 664 octets avant locks ; ce n'est pas toute la mémoire
   du processus. Les scans et solves restent payés sur les quotas parents.
5. **Provenance et image.** 68 sources finales privées identiques aux copies de
   build natif ; jointure au mutant en restaurant sa seule modification.
   Commandes, scènes, traces, preuves, sources et empreintes dans `evidence.zip`.
   Figure du framework issue des comptes natifs, inspectée, avec axes communs.

## Résultats

| Cas | Contrôles premier groupe / classement | Arrivées | Travail / admissions de la tentative | Marge certifiée en secondes |
| --- | --- | --- | --- | --- |
| 12 aller | 696984 / 697865 | 12 | 63895 / 34 | 0.083333338 |
| 12 retour | 168160 / 169059 | 12 | 26280 / 17 | 0.000000000 |
| 24 aller | 1000000 / 1000000 | 0 | 84629 / 11 | 0.533333361 |
| 24 retour | 1000000 / 1000000 | 0 | 107589 / 17 | 0.516666694 |
| 24 ordre | 1000000 / 1000000 | 0 | 102280 / 19 | 0.516666694 |
| 24 repère | 1000000 / 1000000 | 0 | 96168 / 19 | 0.383333353 |

La première colonne compare la première sélection au classement ; la marge est
mesurée contre la borne native livrée à la même racine. La tentative inclut le
scan, le solve, la capture et la composition extérieure. Les nœuds locaux restent
admis même libérés avant la recherche parente. Les comptes ne qualifient pas
une accélération CPU ; les temps contrôlés restent ouverts.

![Contrôles et arrivées](contact-rank-comparison.png)

Bleu : arrivée vérifiée ; rouge : refus au quota. Échelle commune aux six cas.

## Limites et suite

Le classement augmente les marges sur les quatre grands cas, mais coûte aussi
plus de travail de tentative. Les deux petits cas arrivent ; les quatre grands
refusent toujours au million de contrôles. La projection reste diagnostique :
sa borne ne rejoint pas encore la file de recherche. Ces refus ne mesurent donc
pas l'effet d'une borne active.

Suite : composer la borne certifiée dans la préparation privée de recherche
derrière un contrat explicite, vérifier optimalité, héritage et refus, puis
rejouer aux mêmes quotas. Le calcul actif doit rester indépendant de la
capacité diagnostic. Aucun solve gratuit ni double comptage.

Le [travail sur les politiques de fusion](https://cdn.aaai.org/ojs/21747/21747-77-25790-1-2-20220717.pdf)
montre l'intérêt d'étudier le choix des groupes dans des solveurs MAPF discrets.
Le score de contacts croisés testé ici est une hypothèse RGN ; ce lot n'applique
pas leur politique de fusion et ne transfère pas leurs gains.

Les quatre autres grands cas, Recast, Java, GUI et timings contrôlés ne sont pas
rejoués dans ce lot privé. ABI/identités publiques inchangées. Aucune activation,
augmentation de quota, preuve de progrès universel ou clôture de ticket.
