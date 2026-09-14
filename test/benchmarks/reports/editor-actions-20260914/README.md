# Actions et paramètres individuels — 14 septembre 2026

Suite du lot [rapports/chronologie](../editor-reports-20260914/README.md).
La popup n'affiche plus les avertissements permanents ni une case préalable pour
accéder aux valeurs. Marche, saut, chute, escalade et échelle ont chacun leurs
commandes. Les propriétés défilent dans une zone distincte des actions de placement.

`NavigationService` natif compose la route et acquitte ses actions. L'éditeur fournit
les arcs balistiques et les rails guidés d'objets. Jolt vérifie le corps réel contre
la source et les autres agents. Une collision sur une action refuse la frame avant
publication ; l'échelle occupée conserve l'échec et sa position dans le rapport.
Les corps rigides, forces de contact et prises ne sont pas simulés. Les rapports
restent `unverified` après une arrivée sans défaut observé.

Validations Release ARM64 :

- Linux : 92/92 contrats fonctionnels, hors benchmarks ; les derniers changements
  de présentation/sérialisation sont rejoués par les contrats éditeur et captures.
- Windows : 7/7 contrats éditeur/Recast, puis contrats éditeur sur le binaire final.
- Montée/descente d'échelle et escalade avec capsule et boîte, droits refusés,
  hauteur insuffisante, vitesse individuelle, rotation d'objet, obstacle ajouté/annulé.
- Deux hauteurs de saut changent l'apex exécuté ; un agent refusé n'altère pas les
  limites du second. Glissement du vrai champ ImGui de hauteur exercé par événements.
  Le runner sans fenêtre rejoue quatre étapes successives de saut et d'échelle,
  avec quatre acquittements, puis vérifie les codes 1/2/3 d'échec/entrée/validation partielle.
- Contacts terminaux et départs du sol distingués des pénétrations, avec la même
  tolérance spatiale de 1 mm. L'injection contrôlée de l'ancien traitement des
  contacts fait échouer le passage guidé ; restauration puis vert conservés.
  Un second rouge/vert impose la normale réelle de la face : une pente très faible
  ne doit pas être assimilée à un contact plat dont l'agent s'éloigne.
- Ancien relief et 32 cas du corpus externe Recast par plateforme, avant/après
  édition et dans les deux sens : comparaison avec le lot précédent dans la synthèse.
- 21 captures réelles par plateforme ; Clang-tidy complet des 20 unités modifiées,
  0 diagnostic ; duplication au seuil du dépôt, 765 fichiers et 0 clone.

[evidence.zip](evidence.zip) conserve les journaux, JUnit, hashes des binaires et
captures, rapports/scènes ciblés et synthèses externes. [summary.json](summary.json)
donne les résultats exacts et la comparaison des anciens cas. Les synthèses externes
omettent géométrie et traces répétées ; le rejeu produit les JSON autonomes complets.

```sh
ctest --test-dir build/Linux/native-performance -LE benchmark --output-on-failure
xvfb-run -a python3 tools/editor/capture_scenarios.py \
  --build build/Linux/native-performance/tools/editor --output /tmp/editor-actions
```

Reste : dynamique/contact, reconnaissance automatique des prises, dégagement de
certains départs de chute, recherche de toutes les alternatives autorisées,
streaming/hiérarchie, télémétries du laboratoire et macOS. Les outils physiques
existants restent nécessaires. Aucune nouvelle garantie de performance : REG-002 ouvert.

![Paramètres individuels](capabilities.png)
![Saut exécuté](jump.png)
![Échelle](ladder.png)
![Passage bloqué](ladder-blocked.png)
