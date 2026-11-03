# Propriétaire des contrats privés de préparation pilotée

3 novembre 2026, ARCH-001/KIN-001. Les contrats `driven_step.h` et
`driven_preparation.h` ne restent plus à plat sous `internal/rgn/motion/control`.
Ils rejoignent le sous-package existant `preparation` :

- `preparation/driven_step.h` : sélection substituable d'intention et port de
  préparation d'un pas physique, sans publication.
- `preparation/driven_response.h` : source/réponse préparées, checkpoint de suivi
  et admission native partagée ; ancien `driven_preparation.h`.

Les signatures, types, corps, namespaces, budgets, refus et autorités sont
conservés. Les consommateurs Engine, contrôle natif et Lab importent directement
ces propriétaires. Les entrées publiques C++/C/Java restent inchangées.
Les deux mécanismes partagés sont décrits dans la carte des frameworks ; aucun
header global de support, nouvelle hiérarchie ou exception au garde n'est ajouté.

La composition reste celle des cinq contrats : intention géométrique
`MovementCommand`, candidats `DrivenStepPreparation`/`DrivenPreparedIntent`,
contrôles natifs de réponse/support et faits d'origine, admission native suivie
de l'admission extérieure Engine/Lab, puis autorité d'exécution chez l'hôte.
L'origine factuelle n'est pas une permission. `IDrivenIntentSelection` et le
concept `DrivenResponsePreparation` restent les contrats de substitution ;
les sources sont empruntées pour l'appel, les checkpoints liés au contrôleur,
au plan, à l'observation et à l'intervalle. L'ordre des appels, événements,
refus, exceptions et crédits n'est pas modifié par le déplacement.

## Contrôle de la modification

Le garde `check_motion_control_packages.py` refusait les deux anciens headers
racine : ils avaient été ajoutés après la qualification datée de la migration.
Le défaut est reproduit sur les sources courantes, indépendamment du nouveau
test de progression d'avoidance. Les 36 fichiers concernés ne diffèrent que par
les chemins d'imports/liens et le déplacement des deux headers. La comparaison
inverse des préfixes conserve chaque byte source hors ces identités.

Le candidat fonctionnel de mérite temporel reste sauvegardé séparément pendant
cette relocation ; aucune modification de l'algorithme d'avoidance n'entre dans
ce lot. Les neuf refus Ground et les autres dettes restent ouverts.

## Qualification ciblée

Windows et Linux : seize CTests directs et32 tests Python par OS. Premier lot :
neuf contrats (contrôleur, piloté C/C++, branche physique et cinq scènes partagées)
et huit tests du seul `test_motion_control_packages.py`. Complément : Engine,
service et cinq corps Ground, puis24 tests du seul `test_development_scopes.py`.
Le garde contrôle l'ownership et les includes/CBS des238 headers privés de ce
sous-arbre ; ce n'est pas une qualification globale du dépôt.

Les18 objets dépendants recensés sont réellement reconstruits sur chaque OS.
Les12 objets de production et cinq objets de test sont identiques aux objets
en cache avant déplacement. Le dix-huitième, `ground_body_contract_tests.cpp`,
diffère sur les deux OS. Une compilation isolée de cette unité avec tous les
anciens headers/corps et les mêmes flags produit exactement l'objet relocalisé
sur chaque OS : l'ancien cache n'était donc pas une référence fidèle aux sources
parentes courantes pour ce test. Les recettes, empreintes et restaurations sont
conservées ; aucun écart n'est attribué sans preuve à un changement de chemin.
Les trois consommateurs omis du premier build sont compilés explicitement dans
le complément ; les premières captures de hashes restent conservées.

Rejeu actuel : `tools/test/development.py --scope driven-preparation --scope tools
--python-test test_motion_control_packages.py --python-test test_development_scopes.py
--build <arbre-Lab-existant> --path modules/rgn-engine/internal/rgn/motion/control/preparation
--output <sortie-possédée>`. La sélection permanente regroupe les huit cibles et
seize tests des deux lots sans doublon. Aucun Java, benchmark ou suite native
générale. Les arbres/outils configurés et les flags sont conservés.

## Conservation

`evidence.zip` conserve les références, sources déplacées, recettes, logs,
sélections et empreintes d'objets ; `manifest.json` identifie chaque payload.
`python verify.py` vérifie l'archive, le mapping de chemins, les quatre validations
et les comparaisons d'objets. `--current` contrôle aussi les35 sources courantes,
en tolérant uniquement la conversion CRLF/LF de checkout.
Les sources/objets du candidat fonctionnel sont distincts de cette qualification.
Les arbres et références de validation sont conservés ; aucune copie SDK.
Les counts historiques des autres rapports ne sont pas réannoncés comme actuels.

L'archive contient137 payloads,4 022 734 octets bruts dans542 091 octets.
Les deux scratchs clos sont retirés après comparaison de chaque fichier ; les
deux objets de diagnostic sont vérifiés par leur empreinte avant retrait.
Le bilan exact est dans `storage.json` ; aucune contraction du VHD ou mesure
de taille distribuée du SDK n'en est déduite.
