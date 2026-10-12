# Budget CBS temps/mémoire — 12 octobre 2026

Référence : `deb610c5b3482ddc9d80c6755aa93ef41bb69057`, `main`.
Le CBS physique possède une politique fixe et une politique automatique de
croissance sous durée/mémoire utilisateur. Les quotas fixes par défaut restent
1M travail /4096 nœuds /64Mio. Aucun algorithme géométrique ou objectif changé.
Le mode automatique ignore les comptes nœuds/travail ; il conserve leurs
compteurs réels, leur garde de représentabilité et les ledgers PMR existants.
Il ne prédit pas le coût ou la faisabilité d'une requête.

## Cinq catégories vérifiées

1. **Contrat d'admission et calcul d'échéance** : comptes fixes conservés,
   durée automatique positive finie, saturation des capacités de cache dérivées
   du domaine, compteur réel, mémoire, échéance minuscule, annulation prioritaire
   et absence de callback/charge après refus. Conversion pure vérifiée aux
   origines min/zéro/ordinaire/proche de max ; un défaut de conversion du premier
   brouillon est reproduit sous GCC13 et Clang22 avec `long double` binary64
   et UBSan, puis corrigé par une vérification d'addition entière. La précision
   native passe avant/après. Le premier test à1024ticks masquait ce défaut ;
   le cas1023ticks est retenu dans la régression et les preuves rouge/verte.
2. **Consommateurs natifs et corpus historiques** : `cbs-budget`5/5,
   `cbs-bounds`21/21 et `cbs-scale`24/24 Windows GCC13 Release réutilisé,
   dont Recast édité/deux sens. Catalogues automatiques à2/16 participants,
   aller/retour : objectif, routes, pureté, mémoire et libération vérifiés.
   Build Linux indépendant GCC13 Release ; trois contrats sélectionnés passent
   sur la référence et le candidat corrigé. Ce scope n'est pas un CTest global.
3. **C/Java/Studio** : ABI1.125, suffixe CBS64→80 octets, offsets anciens
   préservés. Préfixes40/48/64 fixes, queues partielles et identités/réservés
   invalides refusés. Bindings7/7, FFM réelle et publication locale passent ;
   Java requiert1.125, conserve ses anciens constructeurs fixes et transporte
   le nouveau choix. Studio22/22, compilation desktop, persistance/rapport
   vérifiés. Quatre nouvelles scènes automatiques Ground/Volume aller/retour
   vérifient **huit arrivées** et refus mémoire ; quatre anciennes restent
   rejouées. Garde de parité/registrations, imports Java et155 tests d'outillage
   passent. Aucune capture interactive supplémentaire.
4. **Ressources sur grands catalogues** : huit géométries exactes originales
   à24 participants, mêmes routes/objectifs/configuration physique, limite
   automatique commune1s/64Mio. **Huit échéances**,17,78–20,57M unités admises,
   12788–15233 nœuds et14,58–16,60Mio de pic de recherche. Deux grands aperçus
   bornés admis : retour/ordre528823 unités/199 nœuds et aller/corps296821/88.
   Ces campagnes natives exécutent **zéro pas simulé** ; aucune nouvelle arrivée
   de grand catalogue n'en est déduite. Le contrôle commun5s/64Mio conserve
   **huit échéances**,69,70–87,40M unités et40,11–57,20Mio de recherche.
   Augmenter la durée seule ne résout donc aucun de ces huit cas dans cet essai.
5. **Préservation et profils CPU** : quatre candidats Windows comparés aux
   rapports historiques identifiés par SHA du binaire et de l'entrée, plus un
   couple Linux fraîchement exécuté. Tous les champs hors durée sont identiques,
   après vérification explicite des deux nouveaux réglages dans la configuration
   et sa copie de scène. Trois triplets Windows alternés référence/candidat/
   contrôle appliquent la politique temporelle inchangée : **passed**,
   médianes38,106/37,904/38,373s, contrôle stable ; aucun gain significatif établi.
   Verdict et valeurs figurent dans `summary.json`. Trois captures `perf` réelles Linux :
   `cpu-clock:u`997Hz, DWARF8K, GCC13 `-O3 -g`, FlameGraph
   `d9fcc272b6a08c3e3e5b7919040f0ab5f8952d65`. Poids des périodes CPU,
   zéro échantillon perdu/feuille inconnue ; environ66% des poids ont un parent
   inconnu, donc l'attribution inclusive reste partielle. Les durées profilées
   ne servent pas au garde temporel.

## Architecture, prochaines optimisations et limites

Le port statique `CbsBudgetPolicy` couvre plan d'admission et capacité de
mémoïsation ; chaque politique possède son implémentation, la composition
utilise une table immuable. Les consommateurs ne recopient aucune stratégie.
Le cache automatique tire sa capacité de la cardinalité du domaine, puis de
ses bornes mémoire existantes ; aucune allocation suivant un compte illimité.
Le convertisseur pur d'échéance est partagé avec le transport C d'exécution,
remplaçant le calcul concurrent. Les defaults viennent du schéma généré.
Le baseline numérique reste164 : seul l'initialiseur ABI existant reçoit les
constantes du schéma et un réservé nul ; aucun réglage manuscrit ajouté.

La durée nouvelle commence **après préparation des routes**, avant capture
des participants, et couvre recherche/sortie. Les contrôles sont coopératifs ;
un verrou ou une opération admise n'est pas préempté. L'exécution extérieure
couvre aussi la préparation et garde sa priorité. La limite mémoire mesure
le stockage de recherche admis ; elle ne couvre ni RSS ni terrain/catalogue
préparés auparavant. La garantie exacte/bornée porte sur le catalogue fini.

Profil mixte : CBS inclusif0,14/0,15% du passage fixe,3,73% automatique1s ;
horloge propre0,008/0,012/1,65%. Routage incrémental inclusif12,72/12,55/12,42%,
pression spatiale11,19/11,39/10,73% ; catégories pouvant se recouvrir.
La préparation reste dominante. Réutilisation des informations de paires
entre les deux passages de borne et coût des polls finis restent à améliorer
sous contrats, sans modifier silencieusement les limites utilisateur.

Les huit exacts aux quotas initiaux restent ouverts. Les dix grands bornés/
216 arrivées sont la référence **datée** du lot précédent. Aucun gain de vitesse,
résultat Mercuna comparable, solution universelle ou qualification globale
d'architecture n'est annoncé. PLAN-001/ARCH-001 restent partiels.

## Preuves et incidents conservés

`evidence.zip` contient sources/provenance, scripts, entrées, sorties natives,
receipts/logs, refus et flamegraphs SVG/piles repliées. `perf.zip` conserve les
trois données brutes ; `perf script --no-inline` permet de régénérer les piles
dépliées. `manifest.json` vérifie les entrées par SHA ; archives relues
octet pour octet. Les graphiques ont été inspectés.

Le premier build Windows interrompu ne compte pas comme passe. Le premier
build Linux candidat échoue parce qu'un test de lecteur pur liait à tort le
transport complet ; le test utilise désormais le lecteur réellement partagé,
la FFM vérifie la conversion complète. Premier comparateur Linux : nouveaux
champs oubliés dans la copie de scène, vérification corrigée en conservant les
captures terminées. Affichage du producteur Windows interrompu après une mesure
native terminée : mesure et binaire conservés puis réutilisés. Découverte de
formatage Linux interrompue avant écriture ; inventaire final limité aux sources
modifiées identifiées par Git Windows. Aucun de ces essais n'est déclaré vert.

![Ressources sous durée commune](automatic-resources.png)
![Ressources sous cinq secondes](automatic-5s-resources.png)
![Attribution CPU réelle](cpu-attribution.png)
![Contrôle temporel fixe](fixed-timing.png)
