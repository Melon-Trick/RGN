# ARCH-001 — Stratégies de pinceaux de terrain

Windows ARM64 Release, 30 septembre 2026, référence `dfd9825f`.

Élévation, aplatissement et lissage satisfont `brush_detail::Algorithm` dans des
unités distinctes. Admission, table exhaustive et parcours radial sont partagés.
Le voisinage est préparé seulement par le lissage. `bts_editor_terrain_brush` se
compile sans document, simulation ou GUI ; un garde refuse les includes du document.
L’API du SDK et ses bindings ne changent pas : cette famille appartient à Studio.

Preuves dans `validation.zip`, archivées avec vérification SHA-256 :

- Avant/après : 288 configurations, trois gestes chacune, quatre échelles,
  quatre amplitudes, trois rayons et deux ordres de triangles. Empreintes exactes
  identiques pour chaque opération ; topologie, x/y et finitude contrôlés.
- Refus de paramètres invalides sans mutation, anciennes garanties d’undo et
  d’absence de fissures entre sommets partagés.
- `editor-brush` 6/6, avec replays édités Ground/Volume et interactions : 119,68 s.
- Après corrections d’includes/test du mode sentinelle : `editor-geometry` 8/8,
  GUI compilé, 6,54 s. Douze fixtures négatives des frontières.
- Six unités clang-tidy passent, seuil de complexité 25. Mesure AST : façade
  16 → 2, préparation/lissage 3. Diagnostics initiaux conservés.

Rejeu : `python tools/test/development.py --scope editor-brush`.
Les empreintes exactes sont une caractérisation de cette configuration Windows ;
elles ne constituent pas une garantie de bits identiques entre bibliothèques math
de toutes les plateformes. ARCH-001 reste ouvert ; aucun gain de performance
de navigation ni perfection globale revendiqué.
