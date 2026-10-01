# ARCH-001 — politiques incrémentales séparées

1er octobre 2026, Windows ARM64, build de développement existant.

`SearchPolicy` sépare les préparations LPA* inverse, D* Lite et Bellman–Ford
en lots dans trois unités. Le catalogue immuable sélectionne la politique
une fois par contexte ; le service ne sélectionne plus les identités publiques
pour préparer une requête. Réparation g/rhs, heuristique conservatrice, quotas,
topologie et publication restent partagés. Les kernels CPU/Vulkan restent dans
leurs unités existantes ; cette extraction ne crée aucun nouveau backend.

Le mandat permanent exige ce découpage pour toutes les familles. Les identités,
configurations chaînées C++/C/Java et réglages Studio restent compatibles.

Validation conservée dans `validation.zip` :

- Profil final `development.py --scope incremental` : **21/21**, Java FFM,
  Spotless et Javadoc ; **20,72 s** compilation et validation comprises.
  L'ancien profil intermédiaire de 20 contrats est aussi conservé.
- Tests historiques : source mobile D* Lite comparée à LPA*, changements de
  coûts/topologie, transition champ complet, copies, budgets ; providers,
  Ground/Surface et Dungeon/Undulating, puis Bellman–Ford CPU et transport ABI.
- Garde de catalogue : une identité absente/dupliquée ou inconnue fait échouer
  l'audit, avec mutations négatives ajoutées à la suite de parité.
- Consommateurs GUI/headless compilés ; six tests du runner de développement.
- Clang-tidy : **5/5**, après correction d'includes directs. Diagnostics initiaux
  conservés. Formatage vérifié et seule la racine Git principale visible à l'IDE.
- Audit syntaxique ciblé : six fichiers, 31 méthodes, zéro erreur de parsing.
  Aucun corps non vide identique. Les candidats normalisés sont deux accesseurs
  de données distinctes et les retours de politiques dont le foyer diffère ;
  les deux constructeurs ont un corps vide avec initialisations distinctes.
  Cela ne prouve pas une absence globale de duplication sémantique.

Rejeu depuis la racine avec JDK 25 et le build Ground configuré :

```sh
python tools/test/development.py --scope incremental
python -m unittest discover -s tools/test -p test_development.py
```

Portée : extraction de politiques et compatibilité des consommateurs, sans
changement de comportement attendu. Pas de campagne de performance ou GPU
matériel relancée pour ce découpage. ARCH-001 et les quatre lots PLAN-001 restent
ouverts ; les preuves de foule 128/128 appartiennent au correctif séparé
`crowd-arrival-20261001`.
