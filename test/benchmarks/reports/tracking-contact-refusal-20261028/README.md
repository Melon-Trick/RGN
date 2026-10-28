# Suivi : frontière de contact inévitable

Sous KIN-001/REG-002, base `6153ab3235efc866aa9977b1592556972b49f20b`.
Le lot ne change que la régression native de look-ahead : aucune préférence,
limite, configuration publique, admission ou autorité de production modifiée.

Les quatre seuls CTests `controller-lookahead` / `.hermite` / `.catmull` /
`.natural` passent sur Windows et Linux. Par OS : 192 nouveaux refus, 384 anciens
parcours avec 768 cycles arrêt/reprise, plus les 576 approches discrètes conservées.
Les refus varient cinq axes : échelle, repère, sens, cadence et intention
suivi/freinage. Ils ne prouvent aucune récupération physique universelle.

L'oracle de fixture est indépendant du solveur : dans la direction de la paroi,
`v_next >= v + a*h - J*h²`. Même ce déplacement optimiste dépasse la marge
corporelle ; la vitesse maximale empêche de rejoindre le prisme de raccord.
La position initiale reste pourtant supportée. Les valeurs rationnelles et les
repères cardinaux évitent de fonder ce témoin sur une tolérance de collision.
Le contrôleur doit refuser, y compris lors d'une demande explicite de freinage.
Une déclaration de position supportée ne certifie pas une continuation viable.

L'essai privé de préférence vers position/vitesse de passage est exclu : il
refuse la spline naturelle au pas312 ; limité au chemin réactif, il refuse au
pas493 dans l'autre sens. Les états stderr montrent déjà un contact inévitable
au pas suivant : excès de déplacement minimal 8,784 mm puis 1,013 mm, nettement
au-delà de la précision décimale du diagnostic. Le détail et les sources
rejetées restent dans l'archive. La variante complète est reconstructible en
retirant le seul garde `!anticipate` de la source réactive sauvegardée ; aucune
qualification de cet algorithme n'est revendiquée. Un premier nom CTest invalide
est conservé comme échec de sélection, sans compter comme test exécuté.

La lecture de [Berscheid/Kröger, RSS2021](https://www.roboticsproceedings.org/rss17/p015.html)
rappelle l'intérêt d'un état cible cinématique. Cet essai ne constitue ni une
implémentation de Ruckig ni une preuve de guidage optimal ou sûr à horizon fini.
Reprendre une préférence avec une continuation viable démontrée ; ne pas
confondre correction de vitesse et admissibilité physique d'une trajectoire.
Recast n'est pas rejoué après ce refus direct : son plafond1800 reste ouvert,
sans nouveau succès déclaré. Le compteur reste **128/222, 94 ouverts**.

Le binaire Native restauré est identique à la qualification précédente sur les
deux OS. Revue stricte/cognitive du seul fichier modifié et format passent.
Aucun test Java, rapport Studio, benchmark, profil ou Memcheck n'est lancé pour
ce changement de fixture. Le scratch Linux initial a disparu avant collecte :
le journal CTest du build, contenant les quatre passages, est conservé ; seules
les revues statiques ont été rejouées, avec archivage avant fin du processus WSL.
Aucun résultat de navigation n'a été reconstruit ou relancé pour cette collecte.

Rejeu ciblé : `tools/test/development.py --scope controller-lookahead --path
native/tests/controller_lookahead_tests.cpp --build <build-existant> --output
<scratch-possédé>`. `python verify.py --check-source` vérifie sources, reçus,
refus exclus, comptes et restauration. Stockage et retrait : `storage.json` ;
aucune copie de SDK ni référence de comparaison supplémentaire.
