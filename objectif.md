# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T83 — Reprendre un trajet mixte après une déviation observée

### Contexte et exigences

Le [suivi mixte T82](docs/studio.md#studio-mixed-following) préserve les
ports et peut arrêter le corps sur refus. La
[reprise aérienne](docs/studio.md#studio-mixed-resume) sait repartir
sur demande d'une observation après arrêt. Le
[raccord natif](docs/kernel.md#guide-recovery) et la
[reprise Studio](docs/studio.md#studio-deviation-recovery) existent
sur les trajets homogènes. U18, U19, U21 et U24 imposent leur
composition dans le même moteur. L'utilisateur demande le retour
automatique après une déviation rattrapable et une réponse sûre
si le raccord ne suffit plus.

### P01 — Décider sur les observations et les preuves disponibles

Essayer le raccord borné aux jonctions éligibles du tronçon courant,
sous le même propriétaire et les mêmes crédits. Vérifier qu'il
respecte le prochain port, le mode, le contact et la couverture
physique. Si aucun raccord valide n'est disponible, commander un
arrêt réel puis repartir, lorsque le profil le permet, du reçu
d'arrêt observé vers la destination initiale. La recherche jointe
doit alors reconstruire et vérifier ses raccords depuis le bon
domaine, en gardant les crédits cumulés de l'intention. Distinguer
cette continuation de la demande explicite qui ouvre un nouveau
grant. Une observation ou une géométrie périmée impose une nouvelle
preuve. Une annulation ou un crédit épuisé interrompt la reprise.

Une correction systématique vers le point du guide le plus proche
pourrait sauter un contact imposé. Relancer la recherche à chaque
écart gaspillerait le travail et déstabiliserait l'exécution.
Le raccord local et l'arrêt suivi d'un nouveau plan répondent
à des conditions observables. Cette tranche concerne le trajet
individuel du simulateur. Les calendriers coordonnés et les
parcours régionaux gardent leurs propres propriétaires.
[Brock et Khatib, modification locale sous contraintes](https://ai.stanford.edu/manips/publications/pdfs/Brock_1999_ISER.pdf) ·
[Fox, Burgard et Thrun, trajectoires compatibles avec l'arrêt](https://publications.ri.cmu.edu/the-dynamic-window-approach-to-collision-avoidance) ·
[Koenig et Likhachev, replanification depuis l'état courant](https://www.cs.cmu.edu/afs/cs/Web/People/motionplanning/papers/sbp_papers/integrated3/koenig_dstarlite_aaai02b.pdf)

### Critères de fin

1. Une déviation raccordable rejoint le tronçon courant sous la même
   autorité, avec observation des transferts imposés.
2. Une déviation qui dépasse les raccords autorisés entraîne un arrêt
   reçu, puis une recherche depuis l'état observé jusqu'au but initial.
3. Annulation, manque de couverture ou crédit épuisé ne déclenchent
   ni mouvement supplémentaire implicite ni renouvellement de crédit.
4. Les catégories de suivi et de reprise mixtes concernées passent
   sous Windows et Linux x64.

### Prochaine action

Auditer le traitement des reçus mixtes au raccord et à l'arrêt.
Vérifier que l'admission depuis le vol distingue une demande
explicite d'une reprise sous les crédits existants, puis éprouver
le raccord de même domaine sur le détour de T82.
