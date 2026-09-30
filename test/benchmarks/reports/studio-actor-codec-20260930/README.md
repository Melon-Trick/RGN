# Codec d'acteurs propriétaire — 30 septembre 2026

Base `39942c53`, Windows ARM64 Release. ARCH-001 reste ouvert.

`actors/serialization/actor_codec` est partagé entre persistance et contrôle
canonique de continuation. Placement, programme, domaine, capacités, routage et
politique de mouvement sont des étapes nommées ; leurs opérations et leur ordre
sont préservés. Acteurs/comportements et codec ont leurs cibles sans scène,
Runner ou Jolt. La lecture stricte des vecteurs est partagée avec les scènes.

- Huit équivalences normalisées : six helpers, ordre de lecture, écriture
  canonique. Formats, messages de validation et champs inchangés.
- Complexité cognitive Clang AST : `loadDocument` **127 → 70** ; helpers acteurs
  entre 2 et 10, encodeur 10. Le chargeur nécessite encore un découpage.
  La mesure retenue utilise `complexity-baseline.log` et `complexity-after.log` ;
  la première tentative pointait encore le candidat dans la commande copiée et
  n'est pas utilisée pour la comparaison.
- GUI/headless compilés, neuf contrôles existants passent. Le nouveau contrat
  échoue initialement sur deux attentes de fixture corrigées : un profil vide
  est historiquement invalide, et un profil explicite exige un rayon positif.
  Aucun assouplissement du code de production. Les refus sont conservés.
- Passage final `editor-codecs` : **5/5 en 7,29 s**, codec isolé, scènes, rapports,
  domaines de navigation et lanceur headless. Douze tests distincts réussis sur
  les deux sélections ; pas une nouvelle campagne globale.
- Codec : six programmes, capacités individuelles, permissions de vol legacy et
  explicites, défauts de corridor, entrées invalides et refus des services de
  session dans les données persistées.
- Trois unités clang-tidy et headers de sérialisation passent après correction
  des includes directs ; avertissements en erreurs, refus initial conservé.

[Commandes, traces AST, rapports et équivalences](validation.zip), archive SHA256.
Reste le découpage du chargement de scène, de l'orchestration Studio/Engine et
la revue transversale des fonctionnalités ; cette tranche ne clôt pas ARCH-001.
