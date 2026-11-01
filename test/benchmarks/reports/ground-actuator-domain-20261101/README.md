# Refus de contact : domaine de commande et réponse passive

1er novembre 2026, ARCH-001/KIN-001 ; source `4285d1a40`.

Le refus masse3/sans amortissement au pas390 est reproduit sur Windows et Linux.
Deux investigations privées conservent la même capture physique, le même profil
et le même ledger cumulé. Aucun candidat refusé n'est appliqué ; les checkpoints
du contrôleur sont restaurés. Le hook temporaire est retiré après observation.
La matrice corporelle reste non intégrée et ses assertions restent intactes.

Le servo limite la variation de vitesse demandée à `A*dt`, puis calcule la force
avec la masse réelle. Ici `dt=1/64`, `A=16`, vitesse maximale1 et amortissement0.
Le domaine original couvre déjà les forces disponibles à cette capture :
`max(abs(v_i)) + A*dt = 0,871682 < 1`. Agrandir le span à1,25 ne donne aucun
candidat admis :947 évaluations,1894 pas de modèle,statut4 ; violation minimale
positive. Ce résultat ne justifie pas un changement du gain de production.

| Commande évaluée, mêmes résultats sur les deux OS | Vitesse réelle | Accélération réelle | Jerk réel |
| --- | ---: | ---: | ---: |
| Passive, sans force servo ajoutée | 0,876961 | 6,798689 | 1273,924714 |
| Maintien de vitesse avec gravité compensée | 0,890588 | 4,707775 | 1273,895340 |

Les limites natives restent vitesse1,accélération/décélération16,jerk1024.
Même sans force ajoutée, le contact produit une variation XY ; quatre propositions
de décroissance d'accélération restent refusées (jerk1243 à1274). Les refus sont
des observations du solveur réel, sans réinjection de vitesse ni élargissement
des tolérances. Un ensemble fini d'essais ne prouve pas l'infaisabilité globale.

La suite utile est de vérifier une continuation d'arrêt avant cette capture,
avec le noyau existant, puis d'en préserver explicitement la portée : repos
physique et arrivée au but sont des propriétés distinctes. Il ne faut ni
transformer le refus en retry, ni supprimer la limite de jerk à cause du contact.
Le bounded CBS n'est pas remis en chantier. Compteur128/222,11 tickets inchangés.

La preuve conserve quatre exécutions ciblées de `lab-ground-body`, filtrées sur
le seul groupe masse/amortissement (trois cas par OS/phase), avec leurs échecs,
sources et commandes. Les builds configurés sont réutilisés ; aucun SDK,binaire
ou worktree copié. Le patch de matrice reste disponible dans
[la preuve initiale](../ground-body-matrix-20261101/README.md).
Rejeu historique : appliquer ce patch sur le parent en excluant la fixture déjà
intégrée, restaurer le hook archivé puis lancer `probe.py domain` ou `passive`.
Ces probes diagnostiques ne sont pas des capacités SDK.

`archive.json` indexe l'archive SHA-256 vérifiée ; `storage.json` précise le
scratch exact retiré après vérification et les limites de conservation de `/tmp`.
Validation hors compilation : `python -B verify.py`.
