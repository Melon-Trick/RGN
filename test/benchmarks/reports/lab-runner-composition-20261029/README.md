# Composition partagée du laboratoire

ARCH-001,29 octobre2026. Le CLI et le témoin composé utilisent maintenant le
même `rgn_lab_runner` (`runLab`, télémétrie), lié au `rgn_lab_world` existant.
Le témoin de vrai update Jolt appartient à `tests/support`, compilé une seule
fois dans `rgn_lab_update_witness` et partagé par ses deux consommateurs. Le
wrapping reste une capacité du test GNU64/Jolt statique, jamais du CLI/SDK.
Les anciennes définitions concurrentes dans le test d’observation sont retirées.

Les deux corps de sources Runner/télémétrie et leurs deux objets par OS sont
byte pour byte identiques avant/après. Aucun comportement, défaut, budget ou
algorithme de navigation ne change. Le point d’entrée public `runLab` et ses
options restent uniques. La sélection de faute appartient au seul propriétaire
de test, synchrone et mono-monde ; zéro conserve la livraison sur chaque appel.

Cinq catégories ciblées :

1. Objets et sources Runner/télémétrie identiques Windows/Linux.
2. Même témoin d’observation :288 variantes/252 refus tardifs, zéro état périmé.
3. Parcours composé réel jusqu’au rapport :591 updates Jolt pour591 pas,
   arrivée et tous les contrôles historiques vrais.
4. Cinq seuls CTests Lab par OS,69 refus scalaires/20 bornes,18 parcours de
   corps et Ground conservés ; fichier Python de scopes seul, neuf tests par OS.
5. Frontière de liaison : aucun `--wrap` dans le CLI, présent dans les deux
   seuls tests ; conditions unsupported/skip conservées.

Les12 CSV Ground Windows sont identiques au parent ; frames/événements/
géométrie/scénario procéduraux aussi. Le résumé garde ses contrôles, seuls les
temps CPU varient ; aucun gain CPU annoncé. Les trois unités de tests modifiées
passent les revues stricte/cognitive. Le premier diagnostic d’includes du nouveau
témoin reste conservé : header scénario inutile et fournisseur json_fwd manquant.
Après correction, seul ce test et sa revue sont rejoués ; aucun seuil/suppression.

La validation utilise `tools/test/development.py`, cinq scopes Lab explicites
et le seul `test_development_scopes.py`, jobs2. Linux : sorties vivantes sous
`/tmp`, seules destinations CTest empruntées et original restauré, archive
vérifiée avant copie terminée et retrait. Plafond brut32Mio, builds existants,
aucune copie SDK ; les quatre objets du vieux target, absents du graphe et
identiques aux nouveaux, sont retirés après vérification :387 612 octets Windows
et388 408 Linux. Scratch et22 sorties Windows retirés également, soit11 629 882
octets logiques Windows au total ; `storage.json`. Les builds actifs restent en place.

Ce lot prépare la régression d’échec composée ; il ne corrige pas encore le
reçu/horloge de LabRunner. KIN-001/ARCH-001 et remaining128/222 restent ouverts.
Physique continue/nette, mutations, autres corps et vraie saturation des caches
ne sont pas qualifiés. Pas de campagne Native/Java/Studio/benchmark ou Memcheck
Jolt ajouté ; références physiques/historiques conservées, aucun gain VHD déduit.

`verify.py --check-source` inspecte sources/objets/réceptions/archives sans build.
