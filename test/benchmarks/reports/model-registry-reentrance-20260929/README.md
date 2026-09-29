# Libération des modèles hôtes — ARCH-001

Unregister et clear publient le retrait sous verrou puis libèrent les propriétaires
hors verrou. L'insertion conserve un propriétaire externe pendant l'admission,
y compris un doublon ou un échec d'allocation. Un callback de libération peut lire
le registre et y inscrire/retirer une autre entrée. Réentrer pendant la destruction
du registre lui-même reste interdit par son contrat de durée de vie.

[before-after.json](before-after.json) conserve deux blocages de l'ancienne source,
arrêtés après cinq secondes (unregister/clear), puis trois succès de la correction.
Le cas doublon passait déjà avec cette STL ; il reste une caractérisation utile.
Le checkpoint CTest officiel passe également les trois cas avec timeout dix secondes.
Voir [validation.json](validation.json). Aucun export ni layout C n'est changé.
