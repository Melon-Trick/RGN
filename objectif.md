# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T118 — Recalculer après l'échec prouvé d'un port régional en C et Java

### Contexte et exigences

Les bindings disposent de la recherche régionale, du transfert et du
[départ depuis l'arrêt observé](docs/build.md#java-regional-restart).
Le [noyau régional](docs/kernel.md#regional-route-repair) peut exclure un
port après une recherche physique complète et relancer explicitement le
guide. Le binding doit donner accès à cette preuve et à ses limites pour
U04, U07 et U08.

### P01 — Conserver la provenance du refus et les ports parallèles

Raccorder `RegionalRouteRepair` au registre et au raffinement existants.
La vue est liée au monde, à la topologie, au corps et à un grant explicite.
Seul un échec physique complet de sa propre tentative peut exclure le
triplet origine, destination et action. Le binding doit laisser un
refus de couverture, de fraîcheur ou de ressources visible. Une exclusion
invalide la recherche précédente et l'hôte demande explicitement la
nouvelle sélection sous le budget du propriétaire.

Exclure seulement par extrémités supprimerait aussi des ports valides.
Une relance cachée masquerait la consommation du grant. Retenir des
géométries de toutes les tentatives rendrait la résidence dépendante du
nombre d'échecs. Réutiliser la fenêtre et le registre conserve les deux
plafonds distincts. L'admission reste celle de l'autorité existante.
[Botea et al., raffinement régional](https://webdocs.cs.ualberta.ca/~mmueller/ps/2004/hpastar.pdf) ·
[Dellin et Srinivasa, évaluation différée des arcs](https://arxiv.org/abs/1603.03490) ·
[Koenig et Likhachev, recalcul sous changements](https://publications.ri.cmu.edu/d-lite).

### P02 — Emprunter la vue pour une seule tentative

Le propriétaire du guide garde la topologie, le monde et la configuration
physique. Il réutilise une seule recherche et autorise une seule tentative
physique non transférée. Un plan prêt transfère la fenêtre au propriétaire
de plan habituel. Une tentative échouée reste lisible pour le contrôle
d'exclusion du noyau. Le grant reste partagé et peut survivre au guide si
un plan le retient. Le stockage des exclusions est réservé une fois.
Changer la révision du guide exige une relance explicite. Le parcours
ordinaire garde ses grants actuels. Voir les trois sources de P01.

### Critères de fin

1. C et Java peuvent ouvrir une vue de réparation bornée et relier une
   tentative physique au port exact, au monde et à la recherche.
2. Un résultat physique complet autorise l'exclusion de ce seul port.
   Les refus non probants et les preuves périmées ou d'une autre vue
   laissent les exclusions et la recherche utilisables.
3. Qualifier un port parallèle Ground et Volume choisi après refus,
   le transfert sous la même autorité et le reçu observé. Vérifier le
   plafond d'exclusions, les révisions et le grant cumulé.
4. Rejouer les contrats directs et les bancs natifs de réparation ciblés.
   Documenter les durées de vie et la frontière entre absence de chemin
   prouvée et échec de ressources ou de couverture.

### Prochaine action

Les critères ont été vérifiés sur Windows et Linux. Les durées de vie,
plafonds et résultats sont consignés dans le
[bilan de réalisation](docs/build.md#java-regional-repair). Publier le lot
avant de remplacer ce bloc par la prochaine tâche.
