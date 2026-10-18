# Ownership du calcul des identifiants — 18 octobre 2026

Le garde des packages de contrôle refusait le helper d’identifiants placé à la
racine de `motion/control`. La préparation de guidance a reproduit ce défaut
préexistant ; ce commit le corrige séparément du nouveau comportement.

Le fichier privé passe dans `motion/agent/controller_identifier_storage.h`,
avec les quatre imports de prévision/rollout et Studio. Son contenu est
**identique octet pour octet** : même namespace, fonction, calcul, overflow,
contrat d’ownership et commentaires O(1)/copie O(domains+actions). Aucun
comportement, mode, quota ou API public modifié ; ancien header privé retiré.

Trois catégories :

1. Garde rouge sur HEAD35523cd7, vert après le seul déplacement/import du header
   sur une extraction Git des headers suivis. Cette preuve exclut la guidance
   non encore committée ; le garde courant passe également, sans modifier ses
   règles. La découverte des références propriétaires trouve quatre imports,
   tous migrés ; CMake/CI/scripts/tests ne déclarent aucune autre entrée de ce nom.
2. GCC13 : trois consommateurs de production, fixture et dépendances scène/vue
   recompilés, contrat propriétaire passant et36 variantes de terminal preview.
3. Clang22 : même périmètre compilé et exécuté avec succès. Le SDK restant est
   la référence native du lot35523cd7 ; aucune campagne globale, Java, physique
   Studio complète ou mesure de gain CPU supplémentaire n’est revendiquée pour
   ce déplacement de fichier seul.

Les six unités sont recompilées dans le checkout de travail ; elles ne dépendent
pas du nouveau noyau de guidance. Le garde isolé retient la référence Git exacte.
ARCH-001 et PLAN-001 restent ouverts pour leurs autres obligations.

[Preuves et producteurs](validation.zip), [intégrité](manifest.json).
