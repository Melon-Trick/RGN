# ARCH-001 — stratégies de post-traitement Volume

1er octobre 2026, Windows ARM64, Release, ABI 1.121 inchangée.

Raccourcissement et Catmull–Rom uniforme sont séparés dans `strategies/`,
sélectionnés par un catalogue immuable typé. Le pipeline garde leur ordre et
partage évaluation des segments et admission du coût. Validation finale,
rollback, métadonnées et publication restent au post-processeur. Les formules
et critères d'acceptation historiques sont conservés ; le Catmull–Rom centripète
des trajectoires est un autre algorithme et ne lui est pas substitué.

Preuves dans `validation.zip` :

- Profil final `post-processing` : **8/8 contrats**, Java FFM complet, Spotless,
  Javadoc, **21,30 s** avec build incrémental. Recherche historique, politiques,
  API C et transport Java sont rejoués.
- Contrats ajoutés : catalogue distinct, identité inconnue, désactivation sans
  travail, extrémités et positions uniformes aller/retour, refus d'un surcoût,
  coûts non finis, chemins courts et ordre du pipeline. Les anciens tests
  couvrent aussi édition de terrain, snapshot et refus des frontières sémantiques.
- Clang-tidy : **6/6 unités** sans diagnostic propriétaire restant. Diagnostics
  initiaux conservés ; includes directs corrigés, unique suppression locale pour
  l'identité délibérément invalide du test négatif.
- Audit syntaxique du sous-package : **12 fichiers, 14 méthodes**, zéro erreur
  de parsing et zéro corps identique. Le seul candidat normalisé est constitué
  des délégations publiques vers validation et évaluation, deux contrats distincts.
- Six tests du sélecteur de développement passent ; seule la racine Git principale
  est exposée dans l'IDE. Formatage clang-format appliqué aux unités modifiées.

Rejeu : `python tools/test/development.py --scope post-processing` avec JDK 25.

Portée : extraction architecturale et compatibilité. Aucun nouveau mode public,
aucune campagne de performance relancée, aucune résolution revendiquée pour les
quatre scènes de foule PLAN-001 en échec. ARCH-001 reste ouvert pour l'audit transversal.
