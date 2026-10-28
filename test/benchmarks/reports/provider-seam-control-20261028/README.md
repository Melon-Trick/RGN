# Contrôle des coutures de snapshots

REG-002 / KIN-001 / ARCH-001, 28 octobre 2026. Ce lot modifie uniquement une
fixture et ses helpers ; il ne modifie aucun comportement du SDK.

## 1. Attente obsolète reproduite

Le témoin exigeait au moins 3,99 m/s aux cinq observations, même à deux mètres
de la destination. Avec le propriétaire numérique de `598eceed`, il commande
déjà **3,9474904537200928 m/s** à cette dernière observation. Le candidat donne
les mêmes commandes, bit à bit. Ce refus du test précède le correctif numérique
préparé dans le même workspace ; il n'est pas attribué à ce correctif.

## 2. Contrôle sans couture

Les mêmes sommets, triangles, points, limites et observations sont présentés
dans une vue unique ou deux snapshots adjacents. La fixture exige l'égalité
exacte des vitesses, accélérations, jerks et cibles. Les contrôles de pleine
vitesse restent inchangés avant, sur et après la couture ; le freinage proche
de la destination est comparé à celui du contrôle sans couture.

![Vitesses natives aux cinq observations](control.png)

Le tableau provient des sorties natives conservées. Il vérifie une invariance
de représentation sur ces observations imposées, pas une intégration physique
ou une vitesse optimale dans tout corridor.

## 3. Protocole conservé

Le contrat complet `rgn.provider-link-motion` passe sur Windows et Linux.
Il conserve les contrôles de découpage, quotas de triangles, endpoints,
provenance, dispatch, acquittement, mauvais étage, capacités et transport C.
Le témoin isolé de couture est rouge avec les anciens attendus, puis vert avec
le contrôle apparié, contre l'ancien propriétaire comme contre le candidat.
Ces replays isolés ne constituent pas une qualification complète de l'ancien SDK.

## 4. Helpers de fixture

Le traitement des observations d'action et l'enregistrement de l'exécuteur sont
extraits sans changer l'ordre des appels ni leurs conditions. La complexité
cognitive héritée de `executes` passe de 39 à moins de 25 ; la revue stricte et
cognitive du fichier final passe. Aucun ancien contrôle d'action n'est retiré.

## 5. Preuves et limites

`verify.py --check-source` contrôle les sources sélectionnées, résultats et
empreintes ; sans l'option, il vérifie la preuve datée. L'archive conserve les
deux versions du témoin, les sources de référence, commandes et sorties.
`storage.json` décrit le stockage encore partagé avec le lot numérique actif ;
aucune copie complète de SDK n'est créée. Ce lot ne ferme aucun ticket global
ni la chaîne des sauts Ground générés à travers C et Java.
