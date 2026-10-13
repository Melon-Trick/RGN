# Fixtures Studio CBS : contrat complet du budget fixe

13 octobre 2026 · Windows x86-64 · GCC 13 Release · référence `5f1cc2da`.

Les trois anciens retours bornés échouaient sur la comparaison de configuration :
leurs requêtes contenaient cinq champs CBS, leurs rapports les sept champs du
budget dynamique livré. Le même échec est reproduit sur le binaire de référence.
Les champs anciens et les plafonds sont identiques ; le défaut est dans la fixture.

Le constructeur partagé de formations choisit désormais explicitement `fixed`
et `maximum_seconds=1.0`. La durée reste inactive dans ce mode. Les quotas
1 000 000/4 096/64 Mio, le facteur 1,25, les timeouts, contrôles de corps balayés
et tolérances d'arrivée sont conservés. Le fichier compressé historique reste
inchangé. Aucun champ du rapport ni aucune assertion de consommation n'est retiré.

Cinq catégories de preuve :

1. Échec de référence avec les deux champs absents, valeurs anciennes inchangées.
2. Six contrats de composition ; la nouvelle garde échoue avant la correction,
   puis vérifie les huit terrains et les deux sens, sans changer les géométries.
3. Trois retours Studio standard/ordre/repère : 72 arrivées et oracle corporel.
4. Les mêmes trois retours passent aussi sur le binaire de référence, indépendamment
   de l'optimisation CBS en cours dans le checkout.
5. Campagne de généralisation conservée : terrains, exact/borné, deux sens,
   consommations et refus des places géométriquement bloquées.

Les effectifs exécutés sont dans [summary.json](summary.json). Les replays complets,
la garde rouge/verte et le reçu CTest rouge sont conservés dans [evidence.zip](evidence.zip),
avec SHA-256 et vérification de lecture dans [manifest.json](manifest.json).
Cette correction de validation ne qualifie pas les huit grands exacts, les durées
CPU ou l'optimisation de snapshot encore en cours. PLAN-001 et ARCH-001 restent ouverts.
