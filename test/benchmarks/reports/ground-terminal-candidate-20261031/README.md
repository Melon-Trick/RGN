# Préparation terminale privée et application physique

31 octobre 2026 — ARCH-001/KIN-001 ; référence `9e13d8f9`.

Le noyau de recherche de contrôles existant prépare maintenant, dans le **seul
laboratoire de test**, une courte approche suivie d’une commande de repos. Le
certificat de continuation valide chaque transition et la pose finale au repos.
Les tolérances, limites dynamiques et crédits antérieurs sont conservés. Aucun
algorithme de production, mode SDK, ABI, défaut ou budget public n’est modifié.

Résultat : **12 courts trajets physiques complets par OS**,864 véritables pas par
OS, vitesse et accélération finales nulles dans le rayon résolu. Sur les15 plafonds
historiques,12 sources terminales donnent une prévision certifiée et trois sources
sans fin ordonnée restent exclues. Ces prévisions ne sont jamais appliquées après
le plafond et ne transforment aucun long trajet historique en succès.

![Applications réelles observées](actual.png)

Douze traces natives Windows, trois échelles et deux axes/sens. Gauche : projection
avance/hauteur normalisée par le rayon utilisateur, mêmes axes pour toutes les
variantes ; croix = départ, plus = endpoint résolu, carré = repos réellement
observé. Les pointillés représentent la projection de la sphère d’arrivée ; les
contrôles natifs utilisent bien la distance3D et le support balayé. Droite : norme
de vitesse réelle normalisée par sa limite, temps réellement appliqué. Aucun
contrôle commandé, état prédit ou pose fabriquée dans ces courbes. Figure inspectée.

## Composition et propriétaires

| Rôle | Frontière |
| --- | --- |
| Intent | Fixture : feuille/goal résolu, profil, map d’actuateurs,8 pas d’approche,64 de repos et un sweep explicitement fournis |
| Candidate | Attempt fermé ; préparateur sans accès au World, recherche native partagée et séquence compacte de commandes |
| Certificate | Politique Ground existante : chaque dérivée réelle prévue, support balayé, vitesse/accélération finales nulles et distance dans le rayon |
| Admission | Permission explicite et source courante ; application unique par Attempt, refus conservés |
| ExecutionAuthority | World seul ; chaque application est acquittée et comparée exactement à son premier reçu prédit |

`prepareGroundTerminal` compose `selectMotionControl` sans le modifier ni le
recopier. Les candidats échantillonnés utilisent tous le même worker fermé et
ledger cumulatif. Chaque évaluation redémarre cette capture ; pas de nouvelle
copie SDK/World ni de grant. L’objectif est la distance finale au carré divisée par
le rayon utilisateur au carré. Faisabilité dynamique et support sont obligatoires
sur tout le préfixe et le repos ; le prédicat spatial binaire n’est pas un poids
métier. La recherche ne certifie pas elle-même l’arrivée : la sélection est rejouée
entièrement, puis son certificat terminal doit être accepté. Une sélection refusée
n’est pas une preuve d’infaisabilité globale. Quota/backend terminent par leur
cause typée, sans continuer la recherche ni effacer les opérations consommées.

La durée, le rayon, le timestep, les sweeps, le repère centre/ancre et la commande
de repos sont requis.8/64/1 restent des choix explicites de fixture, pas des défauts
SDK ou une politique activée automatiquement. Aucun seuil ajouté pour arrondir une
vitesse, réduire la précision ou élargir le but. Aucun parking instantané.

Pour N pas et E évaluations : O(E*N) d’orchestration du replay, plus le coût du
noyau numérique déjà documenté, stockage propre O(D), D=7 champs structurels.
Backend/restore, callbacks de support, allocations et destruction sont exclus de
cette borne. Aucun gain CPU/optimalité annoncé. L’exécuteur de test revalide le
suffixe complet sur une nouvelle capture avant chaque application : O(H²) previews
et O(1) valeurs retenues pour H commandes, sous les mêmes crédits. C’est un
protocole de qualification conservateur, pas un exécuteur public optimisé.

## Cinq catégories qualifiées

Trois échelles0,5/1/2, deux axes, deux sens ; terrain et World réels. Chaque source
est réellement au repos après les pas de setup ; aucun reset de pose/vitesse.

| Catégorie | Résultat par OS |
| --- | --- |
| Séquence autorisée | 12 arrivées physiques,864 applications exactes, région finale observée aussi par le contrôleur de la courte route d’origine |
| Permission refusée | 12 refus avant pas réel, Attempt consommé |
| Source mutée après préparation | 12 `staleSource`, aucun renouvellement implicite |
| Ledger épuisé après les trois opérations de capture | 12 `workLimit`, aucune proposition ni application |
| But hors portée de cette courte famille | 12 certificats refusés ; aucune recherche alternative ni promesse globale |

Les864 reçus par OS sont égaux à leur premier reçu de prévision : pose, vitesse,
activité, obstacle et compteurs de contacts. Avant chaque application, la source
réelle est intacte et toute la séquence restante est certifiée. Les12 poses finales
ont une distance au goal comprise entre0,706 et0,785 fois le rayon, vitesse et
différence arrière nulles. Chaque test garde son horizon2048 et son ledger d’épisode
antérieur ; la préparation/exécution consomme7735 à9633 opérations, sans reset.
Ces cas courts ne qualifient pas les routes longues, replans, autres corps ou foule.

## Plafonds historiques : prévisions seulement

Le dernier argument de diagnostic est opt-in :

```text
rgn.lab-physics-branch --ground-attempt <sortie> 0 4 0 64 8
```

L’omission garde le comportement précédent ; le premier paramètre optionnel reste
la prévision neutre. Le second autorise la seule préparation terminale, bornée par
l’horizon de la fixture. Avant cette préparation, il faut la fin ordonnée fournie
par le contrôleur natif ; un plafond loin du but n’autorise pas une corde directe.

Sur15 plafonds par OS :12 séquences certifiées, trois exclusions avant recherche.
62 à81 évaluations de72 pas chacune. Coût ajouté exactement4530 à5917 opérations :
3 pour setup/capture, E*(72+1) pour replays/restarts,1 pour revalidation de source.
Les crédits restent dans le ledger d’origine. Les30 CSV de mouvement réel sont
**identiques octet par octet** au lot antérieur ; configuration, destinations,
états de plafond et prévisions neutres restent identiques. Seuls le nouveau reçu
diagnostic et le travail cumulatif final sont ajoutés. Tous les codes de sortie
réels restent1 ; aucun pas après le plafond, aucune arrivée historique annoncée.

## Validation et limites de livraison

Seul `tools/test/development.py --scope lab-physics-branch` est construit/rejoué
par OS, dans les deux arbres existants. Les sorties antérieures restent identiques
avant le nouveau bloc. Quatre unités finales passent strict/cognitif au seuil25,
ainsi que le formatter LLVM22. Le constat cognitif30 du test est corrigé par la
séparation de l’admission ; son échec et l’include inutilisé initial restent dans
les preuves. Aucun seuil relevé ou warning supprimé. Le renderer utilise les
dépendances WSL déjà installées ; aucune installation Python Windows ni campagne
Python générale nécessaire. Pas de Native/Java/Studio/Recast/benchmark global.

Le préparateur et l’exécuteur restent privés aux tests. Prochaine action : intégrer
la séquence **avant l’échéance** dans un trajet physique complet, avec les mêmes
propriétaires, crédit/horizon, source et observation ; conserver les refus si elle
n’est pas admise. Puis qualifier l’admissibilité des autres cas, perturbations,
composition dense et ports. Aucun raccourci de route, collision collective ou
capacité publique de contact/parking déduit. ARCH-001/KIN-001 restent ouverts,
compteur128/222 inchangé.

Le manifeste conserve sources, commandes et preuves positives/négatives. Scratch
borné à32MiB avant campagne ; retrait vérifié et bilan dans `storage.json`.

Stockage clos : 178 fichiers Windows, 9061135 octets
logiques vérifiés puis retirés ; archive 591612 octets. Scratch Linux
final absent ; aucune prétention de rétention complète de l’ancien `/tmp`.
