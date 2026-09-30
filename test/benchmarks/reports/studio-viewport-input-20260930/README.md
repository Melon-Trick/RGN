# ARCH-001 — étapes d’interaction du viewport

Base `6630b397`, Windows ARM64 Release. Ancienne fonction de frame séparée par
responsabilité : zone, caméra, image, gizmo, palette, rayon, terrain, présentation.
Contexte emprunté, aucun nouveau propriétaire de navigation/ressources.
La fenêtre ne fait que composer les étapes dans l'ordre historique.

- `editor-rendering` final : 6/6, GUI compilé, 7,15 s (contrôles en 4,62 s).
- Vrais événements ImGui sans fenêtre : peinture modifie la géométrie et pose
  un checkpoint annulable ; placement aimanté sélectionne le nouvel objet ;
  vue navigation non éditable ; zoom refusé hors viewport et accepté au survol.
- Contrats historiques d'interaction et domaines rejoués avec gardes transitifs.
- Sept unités clang-tidy passent ; seuil cognitif standard 25 sur tout `viewport`.
  Diagnostic gizmo 31 corrigé par admission explicite, aucune suppression.
- Trois captures réelles (Ground, Volume, onglet terrain) identiques pixel par
  pixel au backend précédent. Empreintes et PPM conservés, fermeture normale.

Le dernier changement après captures ne fait qu'appliquer De Morgan au garde du
gizmo ; les six contrôles et le lint ont été rejoués. Aucun gain de vitesse annoncé.
Commandes de sélection/édition et admission Runner restent ouvertes.
