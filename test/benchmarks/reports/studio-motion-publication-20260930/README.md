# ARCH-001 — publication corporelle Studio

Base `3874d3db`, Windows ARM64 Release. Le contrat acteur certifie le support et
publie un mouvement déjà admis via `ILocalAvoidance`/`IPhysicalAvoidance`.
`bts_editor_actor_motion` compile et se lie sans Runner, scène ou Jolt.
Pose, synchronisation du solveur et métadonnées gardent leur ordre ; le refus de
synchronisation reste terminal, sans promesse de rollback. Aucune nouvelle API native.

- Contrat autonome avec le vrai solveur natif : identité absente, support absent,
  action positionnelle, état d'action, priorité du modèle, réception tenue,
  plafond de trail et refus de synchronisation.
- `editor-motion` : 5/5, GUI construite, continuations et frames différées
  vérifiées ; total 88,11 s, dont 75,71 s de tests.
- `editor-actors` : 6/6 avant et après, dont corpus Recast, Ground/Volume,
  déformations éditées et inversées, modèles/actions et formations.
  Après : build 1,08 s, tests 43,16 s, total 44,88 s.
- **144 rapports fraîchement régénérés identiques hors chronométrages** : champs
  exclus nommés dans `comparison.json`, empreintes SHA-256 des contenus normalisés.
  Quatre fichiers historiques non régénérés ont été explicitement exclus.
- Quatre unités clang-tidy passent ; certification Runner 30 → 14,
  publication Runner 41 → 5. Helpers de publication ≤ 16, garde locale à 25.
- Trois comparaisons de corps préservent calcul et ordre. Garde transitif étendu
  aux backends graphiques/physiques interdits dans les contrats d'acteurs.

`validation.zip` conserve journaux, scripts, mesures AST et empreintes comparées,
sans recopier les 429 Mo de rapports bruts déjà produits sous `build/`.
Le premier lancement ciblé utilisait deux noms CTest erronés ; son refus est
conservé, puis le scope corrigé passe. Aucun seuil de navigation n'a été assoupli.
Les autres responsabilités Runner/GUI et l'audit global ARCH-001 restent ouverts.
