# Travail actif — refonte

État du 3 novembre 2026. Le nouveau [cahier des charges](cahier_des_charges.md)
remplace les anciens objectifs de livraison et la restriction à un seul agent.
Les anciens défauts ne sont pas déclarés corrigés par leur retrait du suivi.
Leur diagnostic et leur code restent consultables dans Git à `0558433dc`.

| Ticket | Type | Statut et prochaine action |
| --- | --- | --- |
| ARCH-001 | Architecture | Refonte convenue, conception ouverte : définir avec l’utilisateur le petit noyau, le support et les bindings avant implémentation. |
| PLAN-001 | Livraison | Préparer un plan court après arbitrage des contrats, profils et cibles mesurables. Aucun nouveau kernel livré. |

Les propositions P01–P06 sont sourcées, pas approuvées. Le chantier courant
retire l’ancien moteur, ses bindings et ses inscriptions actives ; Studio,
FlameGraph et les fixtures utiles sont des matériaux de reprise.
