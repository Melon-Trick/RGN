# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T81 — Lisser les tronçons d'un trajet mixte en conservant ses ports

### Contexte et exigences

U18, U19, U21 et U24 demandent un moteur commun aux domaines et
un lissage composé, choisi par profil. Le [trajet mixte Studio](docs/studio.md#studio-mixed-journey)
qualifie les passages sol–vol–sol avec des contacts et vitesses
explicitement préparés. Studio réserve actuellement les chaînes
à ses scènes compatibles d'un seul domaine. Le noyau possède déjà
les [chaînes de lissage](docs/kernel.md#smoothing-chains), Catmull–Rom,
le gradient projeté et les autorisations de jonctions fixes.

### P01 — Réutiliser la chaîne sous les contraintes de transition

Conserver un guide canonique et le même propriétaire d'exécution.
Identifier les raccords de domaine par les liens déclarés et
protéger leurs phases, leurs états complets et leurs durées.
Laisser le profil sélectionner et ordonner les passes autorisées
pour les tronçons compatibles. Réutiliser la validation de corps,
de contact et de provenance à chaque proposition. Le résultat
suit le contrat existant de proposition puis d'admission.

Séparer le trajet en deux plans ferait perdre la continuité de
vitesse et d'autorité au port. Appliquer une courbe unique à toute
la séquence peut traverser un obstacle ou déplacer un appui. Une
proposition refusée laisse le guide canonique disponible pour
une décision explicite de l'appelant.
[Pivtoraiko, Knepper et Kelly, continuité des primitives](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[Ratliff et al., lissage et validation des trajectoires contraintes](https://personalrobotics.cs.washington.edu/publications/ratliff2009chomp.pdf) ·
[LaValle, validation des mouvements](https://lavalle.pl/planning/ch5.pdf)

### P02 — Protéger les ports dans la préparation Studio

Le graphe mixte possède un modèle réservé à ses transferts déclarés.
Studio identifie les phases préparées par ce modèle et fixe les
jonctions adjacentes dans la permission liée à la révision du guide.
Le registre existant remappe ces jonctions entre ses passes. Le profil
ne peut pas autoriser le modèle de transfert lui-même. Repérer les
ports par leur position aurait perdu l'identité des phases lors d'une
reprise depuis le vol. Ajouter un nouveau type de transition au noyau
dupliquerait ici une information déjà portée par le modèle.

Le balayage consomme un crédit par phase et utilise un tableau borné
par les deux ports de cette scène. L'admission d'un guide conservé
après refus exige une action et contrôle de nouveau la scène et l'état
de départ sous le budget restant. Une publication retire le guide.
Cette limite de topologie appartient à Studio. Le noyau conserve
son contrat générique de permissions et ses quotas propres.
Les trois sources de P01 fondent la séparation des transitions
discrètes, du lissage continu et de sa validation physique.

### P03 — Régler le résidu de vitesse au contact observé

Le détour de qualification se termine au plan physique de réception
avec une vitesse normale résiduelle de 8,88 × 10⁻¹⁶ après intégration
de la commande. Le test d'appui exact déclenche alors une déviation
malgré le même port préparé. L'actuateur mixte résout ce résidu
à la fin de la phase uniquement sur le plan et l'appui observés,
dans la tolérance d'arrêt et la limite d'impulsion déjà configurées.
La position et les composantes tangentielles restent celles de
l'intégration. Élargir la requête de contact générale pourrait
attribuer un appui pendant le vol. Une projection de position
exigerait une nouvelle preuve de trajectoire. Le correctif se limite
aux contacts plans du simulateur, sans réutilisation côté noyau.
[Baraff, contraintes de non-pénétration](https://www.cs.cmu.edu/~baraff/sigcourse/notesd2.pdf) ·
[Catto, résolution des contraintes de contact](https://box2d.org/files/ErinCatto_IterativeDynamicsSlides_GDC2005.pdf) ·
[MuJoCo, activation et résolution des contacts](https://mujoco.readthedocs.io/en/stable/computation/#contact)

### Critères de fin

1. Proposer dans Studio une chaîne ordonnée qui modifie un tronçon
   autorisé d'un trajet sol–vol–sol et conserve ses ports, contacts
   et vitesses déclarés.
2. Exécuter la proposition admise avec une seule autorité et
   observer la réception, les reçus et la destination.
3. Vérifier un raccourci interdit, une révision périmée ou une
   limite de ressources, avec conservation du guide canonique.
4. Rejouer les tests mixtes et les tests de lissage directement
   concernés sur Windows et Linux x64.

### Validation

Deux remodelages sur quatorze phases, mêmes échantillons des transferts
et du sol et même durée jusqu'à l'arrivée sous une seule autorité. Les
trois catégories couvrent le détour, le refus de quota suivi d'un choix
explicite ou d'une publication, et le refus d'autoriser un transfert.
Les 28 tests ciblés passent sous Windows et Linux x64. Les trois
nouvelles catégories passent sous ASan et UBSan Linux. Clang-tidy
parse les unités et headers modifiés sans diagnostic.

### Prochaine action

Archiver la qualification dans la documentation Studio, puis passer
au suivi physique d'un guide mixte.
