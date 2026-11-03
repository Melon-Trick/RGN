# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats approuvés](docs/navigation.md),
avec un petit noyau unifié, des sous-projets Gradle et une première tranche
verticale qualifiée. [Backlog global](remaining.md).

## Tâche courante — T06 : géométrie commune du kernel

### Contexte et périmètre

L'utilisateur approuve les contrats de navigation et demande un produit unifié.
Ground, Volume, les mouvements et Studio doivent partager une géométrie native,
plutôt que réimporter les anciens Vec3 float et helpers dans chaque domaine.
Première dépendance concrète des builders : valeurs 3D double, boîtes englobantes
et enveloppes de triangles. Ne pas annoncer une collision continue, un chemin
ou une navigation à partir de ces seules primitives.

### Décisions de réalisation

- **D01 — Un propriétaire de géométrie.** Header public `rgn/world/geometry.h`,
  implémentation sous `src/world`, sans dépendance Studio/host. Les repères/unités
  appartiennent au contexte qui utilise ces valeurs ; pas d'identité de repère
  répétée dans chaque sommet. Une requête future vérifiera son contexte.
  Sources : S18/S21/S03, précision retenue T05 : S41/S42/S43.
- **D02 — Valeurs et contrats numériques.** Vecteurs double, opérations explicites,
  détection des non-finis. Une AABB n'est créée qu'avec des bornes finies et
  ordonnées ; elle peut être dégénérée comme enveloppe, sans devenir un volume
  physique validé. L'enveloppe d'un triangle n'en prouve ni l'aire ni la collision.
  Pas de tolérance cachée ou clamp. Identités mathématiques uniquement.
  Sources : S18/S43/S03 ; distinctions de représentation : S21.
- **D03 — Robustesse et taille.** Utiliser les mécanismes standard pour norme et
  milieu, sans conteneur/allocateur maison. Calculs sans allocation ni callbacks,
  mémoire bornée par les valeurs. Toute opération arithmétique conserve ses
  limites de représentation ; ne pas promettre une géométrie exacte universelle.
  Alternatives : types de rendu float ou copies par domaine. S18/S41/S42/S43.
- **D04 — Un vrai package natif.** La première implémentation rend `RGN::Kernel`
  compilable/livable, avec les mêmes exports et usages C++20. Qualifier le
  consommateur installé et le lien direct Studio après cette évolution de cible,
  sans lancer leurs campagnes fonctionnelles. Sources : S15/S16/S17.

### Prochaine action

Implémenter ces valeurs et leur admission, puis vérifier les contrats numériques
et les consommateurs directs. Réutiliser les arbres Windows/Linux existants.
Documenter preuves/limites, commiter/pousser ce lot, puis passer au propriétaire
commun des ressources et de la recherche A* ; aucun moteur Ground/Volume parallèle.

### Cinq catégories ciblées

1. Opérations vectorielles et norme/unité sans seuil comportemental implicite.
2. Admission des bornes : ordonnées, dégénérées, inversées, NaN/inf.
3. Centre, fusion, inclusion et expansion sous contrat explicite.
4. Enveloppes de triangles : transformations, dégénérescence et données invalides.
5. Précision : grandes translations, très grandes/petites normes, dépassements
   explicites ; build/lien du package et consommateurs directs sur les OS disponibles.

Les fixtures numériques ne sont pas des défauts de navigation. Aucun scope
global ni benchmark historique d'un ancien moteur n'est une preuve de ce lot.
