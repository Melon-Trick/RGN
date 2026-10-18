# Identité d'export de l'arrivée au repos — 18 octobre 2026

Le garde exact C refusait le SDK ABI1.129 : la fonction publique déjà livrée
`rgn_navigation_rested_arrivals_propose` manquait dans `native_api_1.exports`.
Différence observée : **558 attendus, 559 présents**, cette seule addition,
aucune suppression. Le manifeste nomme désormais cette entrée ; le garde continue
à refuser toute autre différence. Aucun layout, offset, fonction ou version ABI
n'est modifié par ce correctif.

Trois catégories vérifiées :

- Refus original conservé, puis comparaison exacte des **559 exports** passante.
- Contrat C11 de l'entrée/dispatch : onze cas, sorties intactes sur refus.
- Layout courant et préfixe historique1.7 : quatre CTest au total passent ;
  six tests du sélecteur de développement passent aussi. Le garde des exports
  est ajouté aux scopes permanents `bindings` et `rested-arrivals`.

Le premier périmètre Studio avait 48/49 passages et ce refus ; il ne qualifie
pas la structure d'acteur modifiée ensuite. La reconstruction et l'intégration
Studio restent un travail distinct, sans qualification globale de navigation.
PUB-001/PLAN-001 restent ouverts.

[Preuves et commandes](validation.zip) : SHA-256
`b6bd2b3f6ed588702901526224c0cf5beb62a1afe2f81f196d92ed2bcc34a0d0`.
La politique temporaire de rejeu ne change que la sélection des quatre gardes,
avec leurs vrais binaires et seuils. Elle n'ignore aucun symbole.
