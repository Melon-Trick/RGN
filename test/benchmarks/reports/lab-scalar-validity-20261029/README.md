# Admission des scalaires Lab

KIN-001/ARCH-001, 29 octobre 2026 ; base `bbcd73b94690e60b6527e94729be7470f24a24e6`.
Les comparaisons `>0`/`>=0` de cinq champs admettaient `+∞` : distance et période
de l'obstacle, taille du voxel, intervalle de replanification et durée maximale
de requête initiale. Le rouge compilé conserve exactement cinq admissions
inattendues parmi 51 autres cas, après les 18 refus agent déjà qualifiés.

Leurs propriétaires `ObstacleSettings::valid` et `Scenario::valid` exigent
maintenant aussi des valeurs finies. Aucun contrôle copié dans Jolt, Engine,
Java ou Studio : l'initialisation existante refuse le scénario avant de changer
ses références, corps ou observation. Les cinq contrôles ajoutent un travail
scalaire constant sans allocation ; le parcours hérité des B boîtes statiques
conserve son coût O(B). Ce correctif ne revendique pas une optimisation CPU.

## Cinq catégories conservées

1. Catalogue des valeurs : les 23 champs directs `float` des cinq propriétaires
   sont inventoriés dans le header et couverts une seule fois par pointeur de
   membre. Vecteurs, entiers et valeurs dérivées ne sont pas ce catalogue.
2. Non-fini : `+∞`, `-∞` et NaN sur chaque champ, 69 refus par OS (18 anciens
   agents et 51 autres). Chaque refus garde l'observation du monde déjà créé ;
   les admissions incorrectes du rouge ne sont pas envoyées à Jolt.
3. Bornes finies : 20 cas sur les cinq champs corrigés, négatif/zéro/plus petit
   positif représentable/maximum fini. Voyage nul reste admis ; les quatre
   champs strictement positifs gardent leur domaine. Ce sont des contrats
   d'admission, pas une qualification physique des valeurs finies extrêmes.
4. Corps réels conservés : 18 parcours par OS, sphères/capsules, trois échelles,
   deux directions, contacts, sommeil/réveil, 576 maintiens et 72 commandes invalides
   refusées. Aucun snap de position/vitesse, budget ou défaut modifié.
5. Consommateurs : trois seuls CTests par OS, corps/Ground/procedural_hills.
   Les 12 CSV Ground par OS sont identiques au parent conservé
   [compact body](../ground-compact-body-20261029/README.md). Les scénarios
   procéduraux gardent leurs assertions, dont arrivée/collision/replans.

Le retour utilise `tools/test/development.py`, trois scopes explicites,
deux chemins C++ déclarés et `--jobs 2`, builds Release Windows/Linux existants.
Le premier build Windows échoue sans diagnostic du compilateur ; il reste
conservé. La même compilation avec PATH des outils cachés et TEMP possédé
termine, puis expose le rouge fonctionnel. Aucun nouveau build tree, SDK,
compilateur ou version de générateur n'est introduit.

Linux régénère une seule fois le build après le commentaire final du lot CMake
précédent ; outils du cache identiques avant/après. Pour écrire les rapports
vivants sous `/tmp`, le wrapper emprunte le `CTestTestfile.cmake` généré : seules
deux substitutions de destination sont permises, exécutables/autres arguments/
propriétés de test préservés et original restauré byte pour byte. Les deux versions et les
substitutions sont archivées. Aucun cache CMake ni source n'est modifié pour
ce choix de destination. Les revues stricte et cognitive passent sur les deux
unités modifiées, sans suppression ni seuil relevé.

## Preuves, stockage et limites

`qualification.json` lie sources, catalogue, reçus et archive manifestée.
`verify.py` vérifie le rouge, les compteurs 69/20/18, les six passages ciblés,
les quatre revues, les métadonnées de tests et les CSV contre les parents réels.
Les CSV Windows identiques sont référencés par hash, sans seconde copie brute.
Les sorties procédurales Windows et l'unique archive de validation Linux sont
conservées ; aucune paire JSON métier complète avant/après.

Scratch explicitement possédé, plafond brut 32 Mio, réutilisation des builds et
références physiques/historiques actives. Le wrapper Linux archive et vérifie
chaque fichier sous `/tmp` avant copie de l'artefact terminé et retrait du
scratch dans le même processus. Après vérification intégrale de cette archive
et des parents,42 fichiers de scratch Windows et17 sorties de cache sont retirés :
7 833 234 octets logiques ; reçu dans `storage.json`. Les dossiers de sorties
devenus vides sont retirés, les builds/références actifs restent en place.
Aucune contraction du VHD ou qualification globale des writers annoncée.

Pas de campagne Native/Java/Studio/benchmarks ni nouveau Memcheck Jolt : son
incompatibilité libVEX précédente reste inchangée, aucun passage mémoire global
déduit. Les défauts Lab encore manuels, la représentabilité des calculs dérivés,
l'observation après erreur Jolt tardive, contacts/support en mutations, autres
corps Engine et limites physiques continues/nettes restent ouverts. Les anciens
refus linéaires sont conservés ; cette admission ne résout pas ces parcours.
Remaining reste 128/222, 94 ouverts ; aucun ticket global clos.

```sh
python test/benchmarks/reports/lab-scalar-validity-20261029/verify.py --check-source
```
