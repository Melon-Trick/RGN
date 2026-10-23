# Propriétaire du fitting — 22–23 octobre 2026

ARCH-001 / KIN-001, référence `bd89ea07`, ABI1.138, configuration et défauts conservés.
Le fitter possède une tentative synchrone privée, imbriquée dans son implémentation.
Elle retient l’incumbent et compose validation, objectif, construction certifiée,
sélection et réparation de bordure. Les buffers et leurs admissions gardent leurs
propriétaires/lifetimes ; le noyau de certificat et les algorithmes de lissage restent
uniques. Le fichier public conserve valeurs, construction et méthodes de trajectoire.
Les anciens corps remplacés sont retirés, sans nouvelle stratégie ou mode.
Le header public est identique à la référence ; le header d’état privé ajoute
seulement une déclaration de type imbriqué, aucun membre de données.

| Rôle | Contrat existant conservé |
| --- | --- |
| Intent | Path, contrainte, paramètres utilisateur et ledger choisi avant les callbacks |
| Candidate | Implémentation et workspace privés ; le Path diagnostique reste la source authored |
| Certificate | `CurveIntervalCertificate`, provenance géométrique et stamp ; aucun certificat collectif nouveau |
| Admission | Stamps revérifiés avant retour ; refus/exceptions propagent leurs causes et ne publient aucun monde |
| ExecutionAuthority | Reste dans le contrôleur/driver consommateur, hors du fitter |

Cinq catégories :

- **Données et substitution.**1800 configurations par OS :12 modes, deux familles
  de source,72 variations de plans/axes/sens/échelles/translations, puis72 cas de
  refus/exception.1737 réussites,42 refus,21 exceptions et15633 lectures de samples
  par OS. Tous les reçus binaires, sources, ressources et digests/comptes de callbacks
  sont identiques avant/après sur chaque plateforme :1916077 octets Windows,
  1887231 Linux. Pas d’identité inter-OS ni de preuve universelle par une campagne finie.
- **Propriété et publication.**Sept contrats de référence par OS ; trois nouveaux
  tests de durée de vie passent sur l’ancien puis le nouveau code. Le premier
  callback abandonne stratégie et ledger du demandeur ; succès, refus initial et
  exception conservent leur ordre de libération. La copie propriétaire de stratégie
  vit après la libération du pin du budget, comme le paramètre original.
  Les deux CSV C++/C avant/après sont identiques par OS,258 mesures plus leur en-tête chacun.
- **Consommateurs.**50/50 contrats par OS, Java/FFM/publication locale et desktop
  Windows passent. Le périmètre conserve les oracles legacy/classifiés, actions,
  MotionPlan, contrôleurs, mémoire, binding C, Studio synchrone/asynchrone,
  continuation réservée, corpus Recast modifiés et directions opposées.
  Le contrat Windows `undulating-links` non validé à600s dans le lot Ground
  demeure suivi séparément ; il n’est pas effacé ou déclaré passant par ce lot.
- **Architecture et mémoire.**18 comparaisons conservent8012 tokens :4459 de code/
  contrats de production et3553 des anciens tests MotionPlan. Les changements de
  scopes, alias et faits de transition sont explicités dans la preuve, avec les
 1800 reçus et trois lifetimes en contrôle indépendant. Complexité d’entrée120→2,
  raffinage12 ; bordure34→16 avec proposition4 et essai8. Nouvelles phases≤16 ;
 12 étapes compilation/tidy/garde cognitif25 passent, sans suppression nouvelle.
  Memcheck libère62633 allocations du probe et5326 des contrats de propriété,
  zéro erreur/fuite/suppression ; les sorties instrumentées du probe restent identiques.
- **Coût de composition.**Callgrind, même fixture :535824066→535986188 instructions
  totales (+0,0303 %, sorties comprises). L’enveloppe inclusive chaude du build
  public, oracles de fixture compris, vaut365986040→366148148 (+0,0443 %).
  Le clone froid est retenu séparément et n’est pas additionné à cette enveloppe.
  Ces comptes ne mesurent ni latence, ni FPS/RSS ou tous les oracles applicatifs ;
  aucun gain CPU ou optimisation d’algorithme revendiqué. Les admissions et
  complexités restent inchangées ; surcoût de contexte constant documenté.

![Sorties du contrat natif de lissage](fitting.png)

Orange=intégré, bleu=proposition hôte,129 points natifs par variante ; il ne s’agit
pas d’un avant/après entre les couleurs. Les deux CSV avant/après sont identiques
sur leur OS. Figure Windows/MinGW Release inspectée, axes spatiaux à même échelle,
aucun fitting exécuté par Python ; cette géométrie n’est pas une simulation d’agent.

Les premiers prototypes insuffisamment découpés/importés restent dans les preuves
négatives ; l’inventaire cognitif à seuil0 sert à mesurer, pas à passer un garde.
Le garde réel à25 est conservé séparément. Aucun worktree ou façade publique ajouté.
Prochaine tranche : phases de frame Runner et codec transactionnel de formations,
avec régressions conservées. ARCH-001/PLAN-001 restent ouverts ; pas de fonctionnalité
pendant cette migration, ni de clôture des neuf grands refus Ground/huit optimums exacts.

`python verify.py --current` contrôle les sources et reçus conservés sans rebuild.
Les recettes officielles de développement, probes, profils bruts et références
sont dans `evidence.zip` ; le build SDK reste dans les arbres configurés habituels.
