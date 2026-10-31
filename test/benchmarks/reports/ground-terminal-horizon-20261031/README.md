# Continuation terminale dans le temps restant

31 octobre2026 — ARCH-001/KIN-001, parent `4bed3088`.
Le consommateur physique privé Lab accepte maintenant de **préparer une séquence
complète plus courte lorsque la fin de la jambe approche**. Les propriétés
certifiées restent identiques : dynamique sur chaque pas, support balayé, repos
final et rayon du but résolu. Aucun plafond, défaut ou contrat public modifié.

## Cause et contrat

L’entrée explicite `--ground-terminal-journey` utilisait huit pas d’approche et
64 de repos comme une durée incompressible de72. Le cas original arrivait au
point terminal ordonné au pas1996 :52 pas restaient sur2048. Il était refusé
avant toute préparation, même si une autre séquence complète pouvait arrêter
le corps dans ces52 pas. Les deux binaires parents et CSV de refus correspondent
exactement à la référence conservée du lot précédent, sur Windows et Linux.

La durée d’approche explicite reste intacte. Pour l’exécution, la durée neutre
est un **maximum de prévision**, borné par les slots restants après l’approche.
Elle n’est pas une promesse de maintien physique64 pas après l’arrivée : le
protocole existant termine déjà sur repos réel observé et point final ordonné.
Le diagnostic `--ground-attempt` conserve sa prévision exacte d’origine.
Si aucun pas de repos ne tient après l’approche, refus typé `horizonRejected`
sans application. Si la séquence retenue ne certifie pas l’arrêt ou le support,
son refus d’origine reste obligatoire. Aucun raccourcissement d’un certificat
antérieur : le préparateur évalue puis revalide toute la nouvelle séquence.

La composition fournit explicitement cette durée au préparateur commun. Ce
changement ne crée ni algorithme, ni seconde autorité, ni grant, ni retry. Même
source fermée, feuille immuable, permissions et application World unique ; chaque
reçu réel est comparé à sa prévision avant progression. Le ledger reste cumulatif,
libérer une capture ne rembourse rien. La phase terminale reste synchrone dans
un World fixe et sérialisé : aucune garantie face à une perturbation future.

Intent, préparation Candidate, Certificate, Admission et ExecutionAuthority
restent chez leurs propriétaires existants. Seuls deux helpers de fixture sont
modifiés ; préparateur, protocole d’exécution, SDK natif, ABI, Java et Studio
restent inchangés. Le calcul de borne coûte O(1) en temps et stockage propre ;
recherche, replay, oracles, allocations/reclamation et intégrations gardent leurs
coûts. Aucun gain CPU, RSS ou asymptotique revendiqué ; commentaire au calcul.

## Qualification ciblée

Un seul CTest par OS : `rgn.lab-physics-branch`, via `tools/test/development.py`
avec scope `lab-physics-branch` et deux chemins déclarés. Arbres Windows/Linux
existants réutilisés ; aucun autre contrat, Java, Studio ou benchmark extérieur.
Le rouge échoue sur le même témoin mobile avec52 slots ; le vert passe.
Les deux allers-retours permanents et l’ancien parcours sans terminal restent
conservés. Cinq catégories de12 variantes : trois échelles, deux axes, deux sens.

| Catégorie | Résultat vérifié |
| --- | --- |
| Repos déjà réellement observé, un slot | Arrivée, zéro tentative/pas physique |
| Source mobile, un slot | Refus d’horizon, source/temps inchangés |
| Source mobile, huit slots | Même refus, approche seule insuffisante |
| Source mobile,52 slots | Arrêt réel, horizon respecté et reçus acquittés |
| Source mobile,72 slots | Ancienne durée complète conservée, arrêt réel |

Les quatre revues strictes/cognitives des deux helpers passent au seuil25
inchangé ; format LLVM22 vérifié. `qualification.json` contrôle les identités
normalisées des sources réellement testées, les rouges/verts et les96 alias de
CSV parents, en lisant leurs archives sans recopier leurs payloads.

## Rejeu des48 situations affectées, par OS

| Fait | Parent | Après |
| --- | ---: | ---: |
| Aller complet |12 |13 |
| Aller-retour complet |9 |9 |
| Refus dynamique final |26 |26 |
| Refus spatial final |4 |4 |
| Plafond physique final |7 |8 |
| Horizon terminal final |1 |0 |
| Certificat terminal refusé |1 |1 |

**47/48 CSV et mesures restent identiques par OS.** Le seul changement est le
cas original barrière/linéaire/échelle2, index8. Il prépare52 pas, dont43 réellement
appliqués, puis observe l’arrivée au repos au pas2039/2048. Distance au but
résolu0,298255159m, rayon configuré0,4m ; deux vitesses réelles successives nulles,
repos du solveur et point final ordonné vérifiés par les propriétaires natifs.
Sa jambe retour atteint son plafond2048 sans arrivée : le processus conserve
son code1 et `returning=0` après4087 updates. Ce n’est pas un aller-retour acquis.
Les refus du corpus ne prouvent aucune infaisabilité globale.

![Continuation réellement appliquée](terminal.png)

Courbes Windows et Linux superposées : distance au but résolu et vitesse réelles.
Pointillés : rayon utilisateur et ancien refus ; trait gris : plafond inchangé.
Aucune prolongation synthétique après le repos observé.

![Issues et anciens allers-retours conservés](actual.png)

Outil `tools/visualization/render_ground_terminal_journeys.py` : neuf parcours
complets avec observations natives et reçus terminaux, couleur par échelle.
Barres : vert aller-retour, jaune aller seul, gris aucun aller. Les deux images
ont été inspectées. Données du nouveau seul aller réunies par frame dans
`outward-{windows,linux}.json`, sans trou sur0..2039 ni contradiction des sources.

Pour reproduire le cas avec le binaire configuré :

```text
rgn.lab-physics-branch --ground-terminal-journey <sortie-explicite> 0 8 1 64 8
```

## Limites et suite

Le retour désormais accessible reste bloqué près d’un bord du détour ; d’autres
plafonds présentent déjà de l’activité sans progrès. Observer leurs faits de
progression/refus et l’ownership de continuation avant toute récupération
explicitement autorisée ; aucun replan ou renouvellement implicite ajouté ici.
Perturbations, dense, autres corps et ports restent à qualifier. Les profils
Callgrind antérieurs gardent leur scope natif daté ; profil physique Jolt/perf
inconclusif sous REG-002. Aucun contact/parking SDK ni progrès universel livré.
ARCH-001/KIN-001 restent ouverts ;128/222,11 tickets actifs, aucune clôture.

Scratch possédé borné à40 Mo, archives par contenu et alias vérifiés avant retrait.
Aucun SDK, build ou binaire copié ; arbres configurés et références utiles gardés.
Voir `archive.json` et `storage.json`. Le scratch Linux final absent ne prouve pas
une rétention historique complète de `/tmp` ; les phases terminées ont été copiées
par leur wrapper avant sa sortie.

Stockage clos :225 fichiers/9 646 114 octets de scratch Windows vérifiés et retirés ; archive770 616 octets. Scratch Linux final absent, zéro fichier à vérifier, sans prétention de rétention historique complète.
