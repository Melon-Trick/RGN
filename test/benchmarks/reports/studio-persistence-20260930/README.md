# Rapports et transport de fichiers Studio — 30 septembre 2026

Base `428c322d`, Windows ARM64 Release. ARCH-001 reste ouvert.

Les valeurs/verdicts de rapport ne dépendent plus de Document ou Runner ;
l'export JSON est un adaptateur séparé. Le remplacement atomique des fichiers
appartient à `framework/io`, cible compilée sans modèle ni SDK natif. Scènes et
rapports utilisent ce même service. Les codecs privés sont sous `serialization`.

- Douze comparaisons normalisées : verdicts, export, écriture atomique, valeurs
  de scène et huit headers de codecs préservent leurs corps. Le commentaire de
  namespace ajouté par clang-format est exclu de la dernière comparaison.
- 9/9 contrôles `editor-architecture` et GUI/headless compilés : 113,14 s.
  Le nouveau test vérifie les verdicts, le remplacement d'un fichier existant et
  la préservation d'une destination occupée après refus. Les gardes incluent neuf
  fixtures et les nouvelles frontières des rapports et du transport.
- 6/6 consommateurs historiques après correction des includes : 57,98 s,
  rapports corporels, dynamique/actions composées et formations Recast.
- Cinq unités clang-tidy validées, dont deux rejouées après ajout d'un include
  JSON direct et retrait d'un include système devenu inutile. Les refus initiaux
  restent dans les preuves. En-têtes du périmètre inclus, warnings-as-errors.
- Diff whitespace et racines VCS passent. Formats de scène/rapport et ABI inchangés.

[Rapports, commandes et équivalences](validation.zip), archive SHA256 vérifiée.
Le chargement des scènes agrège encore trop de codecs ; l'extraction des codecs
acteurs et la revue du Runner/Engine restent ouvertes. Aucun gain de navigation
ni certification globale du code ne se déduit de cette tranche.
