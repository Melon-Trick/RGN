# Initialisation explicite de la prévision terminale — 18 octobre 2026

GCC13 refuse quatre retours agrégés du helper privé TerminalMotionPreview sous
-Wall -Wextra -Wpedantic -Werror : le membre terminal omet son initialiseur.
Le refus est reproduit sur le propriétaire Studio original de 92e6aa9c,
avant extraction de la préparation ; il ne dépend pas du nouveau contrat.

Le membre devient MovementState terminal{}. Les retours agrégés omis
initialisaient déjà cette valeur ; aucun état physique, quota, défaut métier,
layout public ou résultat de navigation n’est changé. Les mêmes flags stricts
compilent ensuite ce propriétaire original. Aucun diagnostic désactivé.

Trois preuves : reproduction originale refusée (quatre diagnostics), même unité
acceptée après avec flags stricts identiques, puis identité binaire de son objet
optimisé avant/après sous les flags ordinaires configurés. Ce dernier comparatif
est une preuve de code généré, pas un passage du garde strict avant correctif.
SHA de cet objet : 5dc2e92357d5fee38e391e1f7eeb1651f2bd3fea9aa8aba8037f96cfbac34a5b.

Sources originales, header avant/après, commandes et logs sont conservés.
LINT-002 reste ouvert : aucune requalification du scan global ancien,
ni nouveau passage FFM, flamme ou benchmark revendiqué pour ce changement
d’initialisation sans modification des instructions du propriétaire observé.

Archive validation.zip : 16101 octets ; SHA-256 f1e75d08829d6d056403ff67512c1dda39691e071d58a92e3d1e373920b8329f.
Chaque entrée est vérifiée par manifeste. Les deux objets de comparaison restent
dans leurs emplacements Linux temporaires indiqués dans les commandes ; ils
ne sont pas inclus dans Git.
