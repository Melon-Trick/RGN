# Résolution régionale — validation du 18 septembre 2026

Base fonctionnelle `6497ebe0` ; diagnostic de sauvegarde séparé `457446e7`.
Windows ARM64, Release LLVM MinGW 20260826, JDK 25.0.3. Lot finalisé le 21 septembre.
[Contrat](../../../../docs/regional_resolution.md). `evidence.zip` contient les
journaux initiaux et finaux, rapports de duplication et manifeste SHA-256.

- Complet : **157/158 au premier passage**. `editor-domains` a refusé un remplacement
  atomique de scène Windows. Après ajout du diagnostic système, le rejeu ciblé
  passe : **158 contrats distincts vérifiés**, sans annoncer une campagne initiale
  intégralement verte. La cause du refus reste à établir :
  [diagnostic et preuves](../scene-save-diagnostic-20260918/README.md).
- Minimal : **97/97**. Suites Java FFM complet/minimal : passent avec
  `javac -Xlint:all -Werror`. Spotless et Javadoc passent.
- Huit unités natives : clang-tidy final passe. Les premiers scans ont signalé
  deux includes et une copie de texte que le contrat définit avec longueur,
  corrigée en copie de plage explicite ; aucun seuil ou règle désactivé.
- Parité : **268 fonctions C, 13 familles de configuration**, identités des
  statuts de résolution vérifiées. Défauts générés synchronisés ; deux anciennes
  constantes de résolution migrées sans changement de valeur, un initialiseur
  de sortie ajouté au registre numérique (71 candidats). Une seule racine Git IDE.

Les nouveaux contrats vérifient construction à deux résolutions, aller/retour,
reconstruction avec mur, refus dans les deux sens après édition, effet réel du
padding, générations retenues après clear/destruction, refus de budgets et de
chevauchement sans publication, noms UTF-8/NUL copiés sans troncature, callbacks
communs, réentrée et fermeture refusées. Le préfixe C historique de 64 octets
est testé avec padding mémoire indéterminé ; le champ nouveau commence à 64.
La propagation de distance désactivée est vérifiée par C et Java.

Les 21 contrats de benchmarks, corpus Recast, cartes et anciens tests éditeur
sont inclus dans la campagne complète. `obstacle-margin.png`, régénérée par les
tests natifs historiques et inspectée, montre le cycle Ground d'un obstacle ;
elle n'est pas une image du nouveau runtime de résolution.

Audit AST : 1114 fichiers, 6309 méthodes, 126 fichiers avec erreurs de parsing ;
zéro groupe exact substantiel en production/support. Groupes normalisés : C++39,
Java40. Les nouveaux groupes Java rapprochent deux délégations à `NativeQueries`,
des lectures de deux compteurs distincts et des écritures de paramètres de
politiques différentes ; ils ne justifient pas une interface artificielle.
PMD exact : 13 groupes C++ historiques, zéro Java/support. jscpd conserve ses
**deux refus d'imports Java**, seuil zéro inchangé. Pas de garantie globale de
zéro duplication, de zéro code mort ou de lint global fermé.

Aucun algorithme de recherche ni défaut comportemental changé : pas de nouveau
comparatif temporel. Le refus précédent `volume-query` (20/21), REG-002 et la
validation Linux indisponible restent ouverts.
