# Domaine de vitesses étroit — 30 septembre 2026

Base `c61f7419`, Windows ARM64 Release. Aucun ABI, enum public, plafond de
travail ou critère physique modifié.

La projection alternée pouvait répéter exactement le même point double jusqu'à
épuisement, puis refuser un domaine original admissible parce que sa marge
d'arrondi supprimait tout son intérieur. Une passe strictement identique termine
maintenant cette recherche déterministe ; le travail restant permet de réessayer
les contraintes originales. Toute vitesse doit encore satisfaire les demi-espaces,
vitesse/accélération/jerk et intégration float, sans tolérance ajoutée.

Deux régressions échouent sur les anciennes implémentations : conservation du
budget après point fixe et domaine étroit Ground/3D. Elles passent avec le
correctif ; des demi-espaces réellement incompatibles restent refusés.

Validation conservée dans l'archive avec manifeste :

- **14/14** contrats natifs/C/Studio et toute la suite Java FFM, Spotless et
  Javadoc passent en **88,57 s**, compilation comprise.
- Foules historiques 32/64, Ground/Volume, LPA*/D* Lite : tous les corps arrivent,
  contraintes vitesse/accélération/jerk strictes et balayages relatifs contrôlés.
- Huit replays patrouille/vol, monde édité et deux sens : payloads des agents
  inchangés par rapport au lot historique `intent-phases`. L'augmentation du
  pic de rétention relève du raccordement différé Studio précédent ; elle reste
  indiquée dans la comparaison, sans être attribuée à cette projection.
- Quatre unités clang-tidy passent. Le test volontaire de clé d'algorithme 999
  garde une suppression locale commentée de `EnumCastOutOfRange` ; aucun
  avertissement de production ni règle globale n'est masqué.
- Comparatifs `avoidance`, huit alternances et contrôles inchangés : immédiat
  **61,828 → 61,434 ms**, historique **62,206 → 63,110 ms**, plafond **68,427 ms**.
  Checksums et métriques fonctionnelles passent. Pas de gain global annoncé.

La scène dense à **128** agents franchit désormais l'ancien refus à **2,5 s**,
mais refuse le pas suivant à **2,5167 s**. Les contraintes anticipées de
continuation y sont incompatibles avec le mouvement courant ; le diagnostic
géométrique conservé trouve des solutions pour le seul pas physique immédiat.
Cela n'autorise pas à supprimer aveuglément l'anticipation. PLAN-001 reste ouvert
pour ce groupe et les destinations occupées. La sonde de capture a été retirée
avant construction finale ; entrées, refus et contraintes sont conservés.
