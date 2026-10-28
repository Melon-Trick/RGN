# Observation initiale et ancre de route

KIN-001 / STREAM-001 / ARCH-001. Diagnostic ciblé sur `8fce9c17`, Linux,
28 octobre 2026. Aucun algorithme, réglage, budget ou binaire SDK modifié.
Ce rapport complète le [correctif du quota de recherche](../route-feasible-first-20261027/README.md),
sans modifier les résultats bruts de cette campagne.

## 1. Question isolée

Les 96 départs courants des trois corpus produisent 60 arrivées et 36 refus
au premier mouvement. La sonde réutilise leur préparation native exacte :
Dungeon et Undulating walk/links, providers monolithique et streaming, monde
initial puis édité, requêtes dans les deux sens, graine 42. Elle conserve les
observations brutes ; le coût hôte indépendant est identique au consommateur.

Chaque observation est comparée à la première ancre du chemin natif, après
une nouvelle navigation qui restaure le même état de départ. La sonde n'appelle
pas une autre implémentation de mouvement. Il s'agit d'une expérience sur
l'observation transmise, **pas d'une relocalisation autorisée du corps réel**.

## 2. Premier pas

| Fixture courante | Brut valide | Brut refusé, ancre valide | Ancre refusée |
| --- | ---: | ---: | ---: |
| Dungeon | 30 | 2 | 0 |
| Undulating walk | 14 | 18 | 0 |
| Undulating links | 16 | 16 | 0 |

Les 36 écarts à l'ancre vont de 0,452421665 à 3,31205416 m. Le message brut
est conservé : `movement controller rejected the active path segment`.
La validité d'un premier pas n'est pas une preuve d'arrivée ou de support
continu. Une route projetée ne certifie pas le connecteur depuis une pose
arbitraire ; ce constat ne justifie aucun changement des contrôles physiques.

## 3. Parcours réservés complets

La seconde sonde ne rejoue que les 36 observations initialement refusées,
explicitement placées à l'ancre pour cette expérience. Elle utilise le helper
permanent `verifyReservationExecution(..., requireArrival=true)` : première
commande inchangée sous réservation, prévision/replan, nouvelle destination
collective admise, puis commandes jusqu'à l'arrivée. Le plafond existant de
16 384 pas et les limites physiques restent inchangés. **36/36 parcours terminent** :
2 Dungeon, 18 walk et 16 links, avec 36 admissions collectives. Les résultats précis
et compteurs sont vérifiés dans `qualification.json` et l'archive ; aucun
compteur de contrats CTest n'est attribué à ces sondes privées.

## 4. Contrat d'intégration et limites

Le contrat décrit désormais explicitement la distinction dans le guide SDK :
`navigate` prépare une route ; `update` consomme l'observation physique réelle.
Le premier point projeté n'autorise pas à falsifier cette observation. L'hôte
peut choisir un départ supporté ou confirmer une vraie relocalisation sous son
propre contrat physique ; sinon, il conserve le refus. Pas de snap, retry,
allocation de budget ou transfert d'autorité implicite.

Ce diagnostic porte sur les corps de rayon nul des fixtures héritées, sur un
SDK Linux, et sur ces entrées courantes. Il ne qualifie ni corps non sphériques,
ni physique hôte, ni mutations après publication en général, ni les 96 positions
datées du 24 septembre. Ce diagnostic ne démontrait pas leur identité. La [reconstruction contrôlée](../historical-reserved-20261028/README.md)
retrouve ensuite les mêmes départs/buts et éditions dans le producteur commité,
avec des écarts de routes/provenance encore ouverts ; leurs 41/96 résultats
restent datés et ne sont pas remplacés par ce diagnostic.
La case composite de `remaining` et les tickets globaux restent ouverts.

## 5. Preuves et stockage

![Expérience native Linux : observations brutes et ancres comparées séparément](qualification.png)

`verify.py --check-source` contrôle sorties, compteurs, empreintes sélectionnées
et SDK courant ; sans l'option, il vérifie la preuve datée. La première erreur
de compilation de la sonde (macro de capacité Ground manquante) est conservée.
Sa correction aligne le build privé sur le SDK existant ; aucun rebuild du SDK.
Les scripts et sources des deux sondes sont archivés, sans exécutable ni copie
de SDK. Le runner copie les sorties terminées puis retire son scratch Linux.
`storage.json` conserve le bilan final. Aucune nouvelle campagne Java/Studio,
aucun benchmark ou profil sans rapport n'est lancé pour ce diagnostic.
