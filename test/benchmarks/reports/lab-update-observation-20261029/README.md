# Observation après retour d’erreur physique

KIN-001/ARCH-001, 29 octobre 2026, base `3d5398ef657106aa71d594aaa889aeee1449a106`.
Jolt retourne ses erreurs après ses jobs, l’intégration et le déverrouillage des
corps. Le Lab quittait le pas avant de rafraîchir son cache : une erreur affichait
ainsi la position/vitesse antérieure alors que le vrai monde avait avancé.

`PhysicsWorld::Implementation::observe` est maintenant le propriétaire unique
de la capture : initialisation terminée et tout retour de `Update`, avant le
traitement de son statut. Position, vitesse, activité, position réelle du corps
cinématique et compteurs de contacts sont capturés ensemble sous le propriétaire
sérialisé. L’ancien chemin copiant la cible de l’obstacle est retiré. La capture
ne déplace aucun corps, ne réessaie pas et ne délivre aucun certificat de collision.
Un refus avant backend garde le dernier état ; un échec après backend conserve
l’état réellement obtenu et retourne toujours faux avec son diagnostic.

## Contrat et cinq catégories

Intent : vitesse/temps demandés à l’hôte existant. La préparation valide sa force
avant de la soumettre. La publication Native n’est pas une transaction physique :
Jolt reste l’unique autorité qui avance les corps ; son retour peut signaler des
contacts ignorés. L’observation précède alors le signalement d’échec. Aucun nouveau
mode, défaut/budget, type Native/C/Java ou bus n’est ajouté. Le helper de données
conserve des lectures/stockage O(1), plus les coûts propres des verrous Jolt ;
une lecture du corps cinématique remplace l’intention. Aucun gain CPU annoncé.

1. Huit statuts : aucun et les sept combinaisons des trois flags Jolt.
2. Trois échelles, deux corps sphère/capsule, deux directions, trois intervalles :
   **288 variantes par OS,252 échecs tardifs, zéro observation périmée**.
3. Un seul vrai update par requête,576 refus avant backend sans nouvel update ni
   changement du snapshot ; la seconde avance est demandée explicitement.
4. Témoin indépendant : après le vrai Jolt, les corps sont énumérés selon leur
   type physique ; position/vitesse/activité/obstacle et présence de contact
   terrain sont comparés aux observations publiées. Le statut injecté vient
   après cette capture ; une erreur réelle ne serait jamais masquée.
5. Quatre seuls CTests Lab par OS : nouveau contrat,69 refus scalaires/20 bornes,
   18 parcours corporels/576 maintiens/72 commandes invalides, Ground et scénario
   procédural. Les12 CSV Ground par OS sont identiques au parent conservé.

Le premier rouge conserve96 variantes/84 erreurs et84 snapshots périmés. Le même
test final288 est ensuite relinké contre l’objet `physics_world.cpp` original :
252 snapshots périmés, contre zéro avec le candidat. Un seul petit archive Lab
est copié et son membre remplacé, jamais le SDK/build tree. Source, commandes,
identités et sortie rouge sont conservées ; les binaires de comparaison sont
retirés après vérification. Le build principal et ses objets restent intacts.

Le wrapping GNU/Itanium appartient au seul exécutable de test, avec un symbole
partagé entre compilation/liaison dans CMake. Aucune injection n’entre dans le
Lab livré. Le test est explicitement skipped sur les configurations sans cette
capacité (MSVC, Apple ld,32 bits ou Jolt partagé) ; seules GNU64 Windows/Linux
avec Jolt statique sont qualifiées ici. Cela teste le contrat de retour après
avancée réelle, sans prétendre épuiser réellement les caches ou récupérer un abort.

Les quatre CTests passent par `tools/test/development.py`, scopes explicites,
cinq chemins déclarés et `--jobs 2`. Après changement du seul test/câblage, seul
ce test est rejoué. Le seul fichier Python `test_development_scopes.py` passe
sur les deux OS. Revue stricte/cognitive du producteur propre ; premier strict
du test rouge sur le cast de l’opérateur bitfield Jolt pour6/7, diagnostic gardé.
Le test utilise ensuite `bit_cast` depuis sa représentation uint32 fixe, sans
suppression ni changement de valeurs. Ses revues finales passent également.

## Rejeu historique et limites

Sur Windows, les297 frames procédurales ne changent que sur un champ : le Y de
l’obstacle passe de0,07853758335113525 à0,07853757590055466, soit un ULP, capturé
dans le corps réel. Géométrie/scénario/événements restent identiques ; seuls les
deux temps CPU du résumé diffèrent et tous ses contrôles passent. Le test288
ne force pas une divergence cible/corps (`command_differences=0` mesuré) : il
compare toujours le corps réel, pas l’intention. Aucun seuil n’est relâché.

Le consommateur `LabRunner` reste à migrer : son booléen de refus confond encore
échec et non-finitude et ne comptabilise pas l’intervalle terminé/dernière
observation lors d’un échec tardif. Il lui faut un reçu typé distinguant refus
avant backend et résultat d’un pas terminé ; ne pas l’inférer depuis le déplacement
ou une chaîne d’erreur. Ce point reste sous KIN-001/ARCH-001. Pression réelle sur
les caches, physique continue/nette, autres corps Engine et mutations restent
ouverts. Aucun nouveau Memcheck Jolt, campagne Native/Java/Studio/benchmark ou
qualification physique globale. Remaining128/222,94 ouverts ; aucun ticket clos.

## Preuves et stockage

`qualification.json` et l’archive manifestée conservent les sources, rouges,
rejeux et rapports bornés. Linux : sorties vivantes sous `/tmp`, substitutions
des seules destinations dans CTest, original restauré, archive vérifiée avant
copie terminée et retrait du scratch dans le même processus. Plafond brut32Mio,
outils/builds existants et références physiques/historiques conservés. Les copies
Windows fermées sont retirées après comparaison à l’archive/parent :67 fichiers
de scratch et17 sorties de cache,9 119 988 octets logiques ; `storage.json`.
Les dossiers devenus vides sont retirés, les builds/références restent en place. Aucune
contraction du VHD annoncée. Pas de rapports/profils implicites ajoutés au SDK.

```sh
python test/benchmarks/reports/lab-update-observation-20261029/verify.py --check-source
```

Sources primaires : [flags Jolt5.5](https://jrouwe.github.io/JoltPhysicsDocs/5.5.0/_e_physics_update_error_8h.html),
[wrapping du linker GNU](https://sourceware.org/binutils/docs/ld/Options.html#index-wrap).
La copie locale `test/integrations/jolt/Jolt/Physics/PhysicsSystem.cpp` place le
retour d’erreur après la libération des jobs/verrous ; elle n’est pas modifiée.
