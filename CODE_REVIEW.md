# Revue de la refonte RGN

Le [cahier des charges](cahier_des_charges.md) et les décisions explicites de
l’utilisateur remplacent les anciens mandats de migration. L’architecture,
le support et les bindings restent à définir ensemble ; ne pas reconstruire
l’ancienne architecture sous de nouveaux noms.

## Avant un choix

Nommer le besoin réel, les entrées/sorties, le propriétaire et le consommateur.
Comparer les alternatives avec au moins trois sources primaires pertinentes,
leurs limites et la raison du choix. Distinguer exigence utilisateur, proposition
et décision approuvée. Les licences et garanties dépendent des sources réelles.

## Contrats et simplicité

Appliquer SOLID : responsabilité cohérente, extension par un contrat propriétaire,
substitution avec mêmes garanties, interface adaptée au consommateur et
dépendances vers les contrats. Vérifier unités, capacités, erreurs, mémoire,
travail, concurrence et durées de vie. Un contrat n’impose pas une classe virtuelle.
Pas de hiérarchie spéculative, méga-support, bus global ou interface par helper.
Les calculs purs n’exigent pas d’événements. Éviter les noms et couches qui ne
font que renommer une autre responsabilité.

La composition des comportements de steering n’est pas une duplication de leurs
primitives. Les contrats de déplacement restent compatibles avec la physique
réellement exécutée. Smoothing et évitement ne peuvent invalider un mouvement.
Le support technique n’héberge pas d’algorithmes de navigation. Le transport
et les bindings ne décident pas des comportements et ne les réimplémentent pas.

## Configuration et ressources

Réglages comportementaux uniquement par configuration publique : commun et
par profil, avec valeurs effectives observables et validation. Une source
propriétaire des défauts, à définir pour la refonte ; aucun littéral copié dans
les consommateurs. Les constantes mathématiques/structurelles restent justifiées.
Les clés persistées ont un catalogue propriétaire ; un enum représente un
ensemble fermé, pas un catalogue universel de chaînes ou de stratégies extensibles.

Expliciter budgets de travail, mémoire temporaire/retenue et limites des callbacks.
Mesurer le monde, les profils, agents et recherches séparément. La longue distance
ne doit pas imposer la résidence de toute la géométrie détaillée.
Aucun writer runtime implicite ; toute écriture de développement est activée,
possédée et bornée, avec erreur explicite si le disque est plein.

## Preuves et suppression

Tester le composant changé et ses régressions directes. Décrire trois à cinq
catégories utiles pour un comportement ; varier les entrées plutôt que recopier
la même situation. Pas d’exceptions de fixture, hausse de seuil ou succès fictif.
FlameGraph est conservé ; compléter par mesures mémoire et temps non instrumenté.
Une optimisation documente tailles, complexités, hypothèses et coûts exclus.

Une suppression retire source, bindings, inscriptions de build/CI et outils
obsolètes du même propriétaire. Les matériaux retenus de Studio/profilage sont
explicitement des références, pas un produit actif. Ne pas reconduire les anciens
scores de validation ; les preuves négatives utiles restent datées.
