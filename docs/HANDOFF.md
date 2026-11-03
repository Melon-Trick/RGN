# Reprendre la refonte RGN

Lire [le cahier des charges](../cahier_des_charges.md), puis [AGENTS.md](../AGENTS.md),
[tickets.md](../tickets.md), [remaining.md](../remaining.md), [debt.md](../debt.md)
et [strat.md](../strat.md). Le backlog ancien et la restriction mono-agent sont
remplacés par la décision explicite de repartir de zéro, en multi-agent.

Le [lot de suppression](../test/benchmarks/reports/refoundation-20261103/README.md)
est effectué : cinq contrôles Windows/Linux, six tests bootstrap Linux et rendu
SVG FlameGraph. Aucune nouvelle architecture n’est approuvée.
Définir avec l’utilisateur le noyau minimal, le support, les bindings,
les profils et les objectifs mesurables. Ne pas programmer les propositions
P01–P06 comme si elles étaient validées. Trois sources solides par choix.

`docs/edgn/steering.txt` contient une modification utilisateur à préserver sans
la commiter. Il propose 126 entrées et des compositions distance/tangente/facing,
avec implémentation et builder C++ souhaités ; il ne contient pas une réalisation.

FlameGraph reste conservé. Les matériaux Studio/fixtures et les preuves négatives
retenues servent à préparer une nouvelle qualification ; aucun ancien passage
ne certifie le nouveau kernel. L’historique complet de l’ancien produit est
accessible dans Git, notamment au commit `0558433dc`.
