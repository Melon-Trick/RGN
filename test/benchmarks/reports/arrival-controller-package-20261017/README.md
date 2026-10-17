# Propriétaire du contrôleur des régions d'arrivée

17 octobre 2026, base `2cca7738`. Correction d'une violation d'organisation
antérieure au raffinement numérique des prévisions, livrée séparément.

Le garde réel `test_motion_control_packages.py` refusait le contrat privé
`motion/control/arrival_region_controller.h`, ajouté à plat dans le répertoire
des primitives communes. Il n'est ni une primitive générale du contrôle ni un
adaptateur propre aux réservations : les arrivées réservées et réactives le
partagent. Son propriétaire est désormais `motion/control/arrival/controller.h`,
avec l'implémentation correspondante sous `src/motion/control/arrival/`.

Le texte du header est conservé, après normalisation LF. Le corps C++ et les cinq consommateurs
ne changent que de chemin d'inclusion ; CMake pointe vers le nouveau fichier.
Les deux anciens fichiers sont supprimés, sans shim ni duplication. La découverte
couvre sources, CMake, tests, documentation et scripts hors preuves historiques.
Le répertoire parent reste utilisé ; aucun dossier devenu vide à conserver.

## Validation ciblée

1. **Propriété et dépendances** : échec du garde sur la base antérieure retenu ;
   garde réel corrigé et sept tests de non-régression passent sans modifier
   leur whitelist, leurs frontières ou leurs attentes.
2. **Identité du calcul** : comparaison aux fichiers de `2cca7738`, header identique en LF,
   remplacements d'includes et chemin CMake uniquement. Pas de valeur, configuration,
   signature, dispatch ou ABI modifié ; carte des services mise à jour.
3. **Indépendance du correctif numérique** : source déplacée et contrat d'arrivées
   compilés par GCC13 et Clang22, liés à l'ancien SDK immuable `5db7aa25…`.
   Le contrat passe sous les deux compilateurs, sans lier le nouveau noyau numérique.
4. **Compositions Linux** : 11/11 contrats ciblés passent après reconstruction ;
   les consommateurs Engine/Studio sont reconstruits, sous-régions et refus de
   stockage conservés. Le premier 103 reste 102/103 ; ce rejeu ciblé ne le réécrit pas.

Cette correction ne modifie aucun algorithme ni sa complexité. Elle ne constitue
pas une nouvelle mesure CPU, un rejeu global du dépôt ou une clôture d'ARCH-001.
Le défaut fut découvert dans une campagne de 103 contrats : 102 passages et ce seul
refus d'organisation. L'échec initial ne doit pas être présenté comme un passage.

[Qualification et index SHA256](qualification.json), [sources, commandes et logs](evidence.zip).
