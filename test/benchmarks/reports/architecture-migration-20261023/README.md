# Migration des propriétaires identifiés — 23 octobre 2026

La restructuration identifiée dans le cadrage du22octobre est achevée et
qualifiée dans les périmètres ci-dessous. Les cinq rôles Intent, Candidate,
Certificate, Admission et ExecutionAuthority restent une composition des
propriétaires existants, sans seconde architecture Engine ni bus global.
La revue réconcilie16 familles et38 sources d'ancrage : contrats, calculs,
stratégies, adaptation, orchestration et publication sont situés dans leurs
propriétaires. Cette revue manuelle et ses gardes ne certifient pas chaque
ligne du projet ni l'absence universelle de défaut/duplication.

| Unité qualifiée | Preuve conservée |
| --- | --- |
| Capture et tentative de trafic réservé | [Propriétaire et publication](../reserved-traffic-owner-20261022/README.md) |
| Contexte cumulatif de remplacement de cohorte | [Grant, identité, autorité](../cohort-attempt-context-20261022/README.md) |
| Capacités natives et parcours individuels/denses/perturbés | [Cinq portes de composition](../composition-closure-20261022/README.md) |
| Modèles physiques séparés, kernel et registre communs | [Deux producteurs](../motion-model-owners-20261022/README.md) |
| Trois partitions Ground derrière leur contrat | [Producteurs, corpus et refus](../ground-partition-owner-20261022/README.md) |
| Fitting possédant sa tentative, certification/réparation partagées | [Durées de vie et résultats](../trajectory-fitting-owners-20261022/README.md) |
| Codec de formations à valeur privée et publication unique | [524 cas et neuf contrats par OS](../formation-codec-stages-20261023/README.md) |
| Phases de frame Runner, ports et autorité existants | [Windows43/Linux42 et rejeux](../studio-frame-pipeline-20261023/README.md) |

La dernière tranche ne change que trois fichiers Studio depuis `6bf2cd0b` :
codec, Runner et son header. Les arbres natif/C, Java et configuration sont
identiques à cette référence qualifiée50/50+FFM/publication par OS. Le retrait
d'EES reste effectif : exact0 et boundedArrival1, identité2 réservée/refusée.
L'ancien texte contradictoire du catalogue et la priorité obsolète du plan
d'architecture sont corrigés dans leurs entrées existantes.

Les nouveaux helpers Runner composent une machine à états ; ils ne créent pas
une famille d'algorithmes. Leurs faits locaux sont synchrones, sans nouveau
grant ou exécuteur. Les helpers du codec conservent leur contrat de valeur,
sans hiérarchie virtuelle ou événement par champ. Les chemins remplacés sont
retirés ; aucune façade de compatibilité concurrente, fichier ou package devenu
vide dans ces extractions. Les services déjà partagés ne sont pas réimplémentés.

ARCH-001/PLAN-001 restent ouverts pour des obligations distinctes :

- qualité de kernels/tests hérités, dont `makeIntent`33, padding Runner et
  initialisation `ActorObservation` ; aucun « zéro warning » global ;
- classification/migration des coefficients et réglages hérités, sans élargir
  le baseline numérique ni changer les défauts pendant cette restructuration ;
- qualification temporelle Windows `undulating-links` :600s dépassées aussi par
  le builder original ; ce résultat reste non validé sous REG-002 ;
- fonctions de PLAN-001, neuf grands refus Ground, physique hôte externe et
  budget mémoire transversal ; les huit optimums exacts CBS restent hors
  critères de livraison acceptés, sans les déclarer résolus.

L'objectif général remaining reste suspendu. Aucune fonctionnalité, algorithme
ou optimisation supplémentaire n'est introduit par cette clôture de migration.
L'audit global des contrats de chaînes demandé ensuite est un suivi distinct ;
une clé JSON de format ne devient pas automatiquement un enum de domaine.

`qualification.json` conserve les observations de revue, hashes des38 sources,
identité des arbres SDK et liens cryptographiques vers les huit preuves.
Chaque vérificateur subordonné a été rejoué ; ses sorties sont conservées ici.
`python verify.py --current` contrôle ces reçus et les sources courantes ; sans
`--current`, la qualification reste une preuve datée, sans promesse globale.
