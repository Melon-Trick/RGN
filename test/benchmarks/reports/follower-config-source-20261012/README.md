# Follower : valeurs utilisateur et défauts partagés

**12 octobre 2026 · ARCH-001.** Les réglages du follower restent choisis par
l’appelant. Les cinq initialisations C++ recopiées utilisent maintenant les
constantes générées du schéma : tolérance de waypoint, look-ahead et freinage
sous `runtime.controller`, vitesse et accélération sous `runtime.agent`.
Le défaut d’arrivée utilisait déjà cette source. Aucun champ, valeur actuelle,
layout ABI ou règle de validation modifié.

La fabrique Java `MovementControllerConfig.defaults()` appelle désormais le
constructeur complet avec le défaut d’arrivée généré. Les anciens constructeurs
gardent leur contrat explicite de compatibilité : arrivée selon la tolérance
de waypoint. Ils ne déterminent plus le défaut de la fabrique.

Le mandat permanent d’interdiction du hard coding métier est inscrit dans
`AGENTS.md`, `CODE_REVIEW.md`, `convention.md` et la documentation de configuration.
Le schéma définit les défauts des valeurs omises ; les algorithmes reçoivent les
réglages typés et validés de l’utilisateur, sans rétablissement caché des défauts.
Les identités mathématiques et contraintes structurelles justifiées sont distinctes
des paramètres métier ; la liste numérique existante n’autorise pas de nouveaux
réglages écrits à la main.

## Quatre catégories vérifiées

1. Source commune : générateur `--check`, garde des défauts numériques et **16 tests**
   de son audit passent. Seules les cinq entrées migrées sont retirées du baseline.
   Les **164 candidats restants** incluent des structures/ABI ; ce nombre ne représente
   pas 164 défauts métier confirmés. La garde des imports Java passe.
2. Trois contrats directs : follower, schéma et baseline numérique passent.
3. Scope `motion-tracking` : **12/12** natifs, corpus Recast, mondes édités et
   consommateurs Studio ; Gradle `check nativeTest` et FFM passent après recompilation.
4. Revue du chemin des valeurs et preuve conservée : les paramètres du contrôleur
   et du profil utilisateur sont copiés vers le follower par `MovementController` ;
   conversion C et codec Java conservent les champs, le record Java accepte des
   valeurs explicites. Les tests existants gardent les cas non défauts et les refus
   de paramètres invalides. CRC et SHA de l’archive/source sont vérifiés.

Les codecs Studio conservent les champs `controller` et `profile` persistés.
L’exécution utilise ces valeurs ; pour les formations, le rayon de place est
réduit de la projection du but selon son contrat géométrique, pas remplacé par
un nombre fixe. Les préréglages Studio de `ActorDefinition` et leurs fallbacks
de lecture (`actor_codec.cpp`) restent à migrer dans leur propriétaire avec
compatibilité des scènes. La revue des coefficients techniques du suivi de
trajectoire reste également ouverte sous ARCH-001. Aucune conformité globale
ni fermeture de ce ticket n’est annoncée.

`evidence.zip` contient les contrôles, JUnit, logs Gradle, source des changements
et producteurs. Reproduction : `check_config_source.py`, `check_follower.py`, puis
`tools/test/development.py --scope motion-tracking --build build/Windows/editor`.
Garder Gradle et son cache accessibles ; les tests temporaires utilisent un TMP
local au workspace. Les anciennes preuves de refus de permissions appartiennent
au [lot clearance](../volume-clearance-rows-20261012/README.md) et restent conservées.
