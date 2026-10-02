# Copie de callable portable — 2 octobre 2026

Les trois contrats scheduler échouaient avec libstdc++ 13 : construire une
`std::function` depuis un temporaire puis la déplacer ne garantit aucun appel
au constructeur de copie du callable. Le test exige pourtant cet appel pour
observer sa réentrance dans `stats`.

Le test passe une tâche propriétaire par lvalue à l’admission, ce qui exerce
la copie au passage de l’API, avant ses verrous. Les assertions de réentrance,
exécution, ownership et restitution du budget restent identiques. Aucun code
scheduler ne change. La variante libc++ peut encore exercer des copies lors
des déplacements internes.

Avant : trois refus dans la campagne complète Clang 22/libstdc++ 13.
Après : trois contrats ciblés passent via `development.py` et la sélection
retenue dans `evidence.zip`. Ce résultat ne qualifie pas tous les schedulers
ou plateformes ; la campagne complète se poursuit séparément.
