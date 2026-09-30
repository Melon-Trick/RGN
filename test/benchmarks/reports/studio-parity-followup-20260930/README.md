# ARCH-001 — Garde de persistance après migration Studio

30 septembre 2026. La validation kernel élargie révèle une référence périmée dans
le garde C++/C/Java : il lisait `src/settings_json.h` au lieu du propriétaire
`src/serialization/settings_json.h`. Les deux CTests de parité échouaient avant
la correction ; les 26 autres contrôles du profil passaient.

Le chemin est corrigé sans réduire les champs vérifiés. Une fixture supprime
`fixedTraversalCost` dans ce codec et exige un diagnostic de persistance.
Résultat : 551 entrées C, 51 configurations ; cinq tests du garde passent.

`validation.zip` conserve le refus initial, le rapport final et les fixtures,
avec vérification SHA-256. Rejeu : `python tools/test/check_java_api_parity.py`
et `python tools/test/test_java_api_parity.py`. Les succès de composants Studio
précédents ne couvraient pas ce consommateur transversal.
