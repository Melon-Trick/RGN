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

### Prochaine action

Suivre les métadonnées des ports du graphe joint jusqu'au guide
préparé. Vérifier comment les permissions de jonction fixe se
propagent dans chaque passe de la chaîne. Préparer une scène qui
permet une modification interne observable sans déplacer les ports.
