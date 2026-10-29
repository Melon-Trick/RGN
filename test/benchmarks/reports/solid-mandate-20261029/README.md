# Mandat SOLID explicite — ARCH-001

Demande utilisateur du29 octobre : imposer et écrire SOLID en complément des
conventions et des cinq contrats. Le mandat canonique est dans
[CODE_REVIEW.md](../../../../CODE_REVIEW.md#solid-obligatoire).

Les cinq principes ont des critères concrets : responsabilité et propriétaire,
extension au point de composition, garanties de substitution y compris refus et
budgets, interfaces par capacité, sens des dépendances. La checklist d’acceptation
exige leur revue ; AGENTS et convention renvoient à la même source. Les violations
touchées sont à corriger avant intégration, les dettes héritées restent suivies.
Les contrats statiques et helpers purs sont conservés ; aucune obligation de
classes virtuelles, allocations ou fichiers supplémentaires par fonction.

Relecture limitée aux huit documents modifiés : règles, cinq principes,
compatibilité avec le mandat de composition, liens locaux et suivi ARCH-001.
`git diff --check` et contrôle des liens ajoutés passent ; compteur remaining
128/222 inchangé. Aucune production, ABI, configuration ou fixture modifiée.
Aucun build/test de navigation lancé pour cette modification documentaire.

Cette exigence ne constitue ni un audit SOLID global réussi ni une clôture
d’ARCH-001. L’investigation physique Ground en cours reste indépendante.
