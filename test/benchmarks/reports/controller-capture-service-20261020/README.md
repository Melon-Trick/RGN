# Capture privée partagée — 20 octobre 2026

Le propriétaire de snapshot quitte `motion/avoidance/intents` pour
`motion/control/schedule`. Intentions et préparations peuvent composer le même
contrat de capture/identifiants ; les anciens fichiers sont retirés et CMake
place désormais le service dans le noyau mouvement. L'admission locale devient
optionnelle pour les consommateurs autonomes ; les consommateurs existants
gardent leur surcharge avec ledger obligatoire et les deux leases.

Trois contrats Windows du candidat de travail passent : capture, remplacement
de prévision et frontières du contrôle. Le JUnit extrait conserve leurs sorties.
Ils vérifient quotas exacts, coexistence ancien/nouveau, refus sans remplacement,
move/reset, copie de route partagée et destruction avant restitution des crédits.
Les consommateurs existants et leurs signatures restent compatibles. Les
nouveaux modes de préparation/ports publics ne font pas partie de ce commit.

Capture O(I)+S en temps, O(I) en identifiants, I étant le nombre d'identifiants
stockés et S le snapshot existant. Géométrie immuable partagée, coûts des
allocations/destructions supplémentaires ; aucun gain CPU revendiqué.
Cette preuve ciblée provient du candidat comportant aussi le lot de préparation
en cours ; elle ne constitue pas une campagne autonome/globale du dépôt.
