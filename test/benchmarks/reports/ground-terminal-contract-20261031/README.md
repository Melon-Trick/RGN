# But résolu et repos physique du consommateur Lab

31 octobre 2026 — ARCH-001/KIN-001 ; référence `a93f71d4`.

Le diagnostic privé comparait l’arrivée au **but demandé brut**, alors que le
service et le contrôleur suivent déjà l’endpoint résolu du chemin. Le consommateur
utilise maintenant cette ancre de sa feuille admise. Rayon, préfixe de chemin,
vitesse physique et différence arrière restent exigés sans modification.
L’Engine de production garde sa sémantique ; aucun défaut ni budget ne change.

![Témoin physique des deux buts](goals.png)

Coupe native x/z, y identique, rayon0,2m dans les deux cas. Le corps réellement
endormi est à−4m ; demande vers−3,81m/z0,1 et feuille vers−3,81m/z0,05.
Sa distance au but brut est0,214709m, à l’endpoint résolu environ0,196469m.
Le renderer lit le vrai log natif ; aucune trajectoire ou pose fabriquée.

## Correction et preuves

`AttemptJourney` emprunte désormais un `ostream`, permettant le même consommateur
sur un fichier explicitement possédé ou un sink mémoire de test. Le code d’arrivée
lit le dernier point de la feuille déjà installée ; une feuille vide est refusée.
La distance brute reste dans le CSV pour conserver la provenance et les comparaisons.
Aucun World/curseur/actuateur n’est modifié par la résolution du but.

Trois catégories physiques, douze variantes chacune **par OS** : échelles0,5/1/2,
deux axes et deux signes. Source réellement endormie, ou réellement mise en
mouvement par un pas World ; une seule proposition/application autorisée ensuite.

| Contrat | Résultat |
| --- | --- |
| Repos dans le rayon résolu, hors rayon brut | 12 arrivées observées |
| Corps réellement mobile, malgré proximité du but | 12 arrivées refusées |
| But brut proche, corps hors rayon résolu | 12 arrivées refusées |

Les72 cas Windows/Linux passent. Le même premier cas, compilé contre l’ancien
consommateur, échoue : corps inactif, vitesse nulle et pose réelle inchangée, mais
refus à0,214709m du but brut. Seul son type de sink est adapté de fichier à ostream ;
son prédicat d’arrivée original reste intact. Source/flags/link/logs/hashes sont
conservés, objet et exécutable reconstruisibles retirés après validation.

Seul `lab-physics-branch` est construit/rejoué par OS. Les anciennes sorties avant
le nouveau bloc de contrat sont identiques. Trois unités finales passent strict
et cognitif ; le premier include inutilisé est corrigé sans suppression. Le
premier lancement du témoin négatif a échoué avant compilation : parsing Windows
du chemin de compilateur. Son driver corrigé réutilise le chemin exact du cache.
Aucun Java, Studio, Recast, Native indépendant ou benchmark global lancé.

Les quatre familles privées antérieures sont conservées : **96 CSV identiques
au précédent lot**, chacun comparé à son OS. Les48 allers-retours par OS restent
incomplets ; ce correctif du checker ne les requalifie pas en succès. Le cas
projeté déjà au repos prouve la correction du consommateur, pas le progrès
universel du solveur ni de la locomotion physique.

## Prévision neutre explicite

Le diagnostic accepte un dernier argument opt-in `neutral-preview-steps` ; omission
ou zéro n’ajoute aucune prévision. Le nombre est borné par l’horizon de la fixture.
Après un plafond seulement, un nouvel Attempt capture le même World. Le replay
commun évalue les commandes neutres sur le backend isolé ; validation de source,
limites dynamiques et support balayé restent leurs contrats existants. Le World
réel demeure identique avant/après. L’Attempt ne reçoit aucune application ni
permission, et n’autorise pas un arrêt physique.

Sur les15 stagnations par OS, une prévision explicite de64 pas donne :

- 15 replays complets,64 segments supportés, violation dynamique maximale0.
- 15 repos finaux, vitesse et accélération nulles, sommeil observé sur la branche.
- **14 poses finales hors du rayon résolu** ; une seule y reste.

La neutralisation peut donc arrêter le corps tout en perdant l’admission du but.
Il faut qualifier l’approche et le repos conjointement. Elle ne remplace pas
l’actuation courante, ne relève pas le rayon et ne transforme aucun refus en retry.
Les trois pilotes32 pas montrent aussi que sommeil et dérivées nulles sont des
faits distincts ; aucune durée de repos par défaut n’est ajoutée au SDK.

Toutes ces opérations utilisent le ledger cumulatif de l’épisode.64 pas ajoutent
69 opérations : setup3, restart1, intégrations64, revalidation1 ; aucun remboursement
au teardown. Le devis du worker est inchangé. La future projection n’est pas un
reçu d’application ; elle ne prouve pas une transaction atomique du monde externe.

Reproduction sur build configuré, output explicite :

```text
rgn.lab-physics-branch --ground-attempt <sortie> 0 4 0 64
```

L’argument supplémentaire est un outil de test, pas un nouveau mode de navigation.
Le code1 conserve l’échec du trajet réel malgré le repos futur prédit.

Suite ARCH-001/KIN-001 : préparer un candidat d’approche/arrêt dont le repos
reste admis dans le but résolu, sous la même source et les quotas ; conserver
ensuite les refus d’ajustement/support, puis perturbations, dense et ports.
Aucun corps téléporté, vitesse arrondie, arrêt instantané ou contact SDK livré.
Compteur128/222,11 tickets actifs ; aucune case composite close.

## Stockage clos

356 fichiers de scratch Windows,15834507 octets logiques, vérifiés puis retirés ;
archive dédupliquée736664 octets. Le témoin négatif reconstructible (objet/exécutable,
13291665 octets) avait été haché puis retiré séparément. Scratch Linux final absent ;
aucune prétention d’archiver tout l’ancien `/tmp` disparu entre invocations.
Builds configurés et références actives conservés, aucune nouvelle copie SDK.
