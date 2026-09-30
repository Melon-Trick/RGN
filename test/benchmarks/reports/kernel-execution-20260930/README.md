# ARCH-001 — Contrôle coopératif dans le kernel

Windows ARM64 Release, 30 septembre 2026 ; référence de départ `54ba3343`.

`framework/execution/cooperative_control.h` possède la composition des signaux,
leur polling emprunté et l’échéance monotone. Aucun observateur, Engine ou statut
de navigation n’entre dans le kernel. `QueryControl` garde exactement ses champs,
leur ordre et ownership. Planning traduit le résultat technique en `PathStatus`.
Lectures atomiques relaxed, ordre primaire/runtime/horloge et priorité de
l’annulation sont conservés ; le polling n’alloue ni ne copie de propriétaire.

Preuves conservées dans `validation.zip`, vérifiées par SHA-256 :

- Première campagne : compilation 176,81 s, 26/28 contrôles ; deux gardes de parité
  lisent un ancien chemin Studio. Refus conservé, correction séparée dans
  `a1b8abcd` et [preuves dédiées](../studio-parity-followup-20260930/README.md).
- Final `framework` : **28/28 et Java FFM/contrats/Spotless/Javadoc passent**,
  25,67 s ; compilation incrémentale 0,20 s. ABI 1.120, 551 entrées/51 configs.
- `query-execution` : cinq anciens consommateurs passent, 6,78 s.
- `framework-core`, build minimal : kernel seul passe, 10,75 s. Ce n’est pas
  une nouvelle validation de tous les bindings/consommateurs minimaux.
- Trois unités clang-tidy passent, dont le consommateur Ground du statut partagé.
- Contrats d’ownership, composition, flags nuls, sources successives, délai expiré
  et priorité d’annulation ; compatibilité des champs de QueryControl vérifiée.

Rejeu : `development.py --scope framework`, puis `--scope query-execution`.
Il s’agit d’une extraction du mécanisme, sans nouvelle politique de navigation.
Transitions de session, autres responsabilités d’Engine et revue globale ARCH-001
restent ouvertes ; aucune performance globale revendiquée.
