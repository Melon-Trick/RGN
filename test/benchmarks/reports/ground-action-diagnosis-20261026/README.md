# Diagnostic d'exécution des actions Ground

Base **658abbb4**, Linux seulement, aucun changement de production. Le SDK
existant est réutilisé ; aucune nouvelle copie de SDK ni hausse de budget.

Le rejeu porte sur les routes des six configurations Recast dont le nombre
d'actions diffère, avant/après édition et dans les deux sens. Les 37 différences
contiennent **43 routes avec actions**, soit **54 actions sélectionnées**. Le
rejeu Engine conserve leur nombre après planification depuis les endpoints
résolus : **35 arrivées**, **46 actions exécutées et acquittées**, **huit refus**.
Le transport hôte est une interpolation cinématique en 32 propositions suivie
d'un acquittement et d'une observation de support. Ce n'est pas un test de
contact Jolt ni de conservation de l'élan.

Les huit refus se décomposent ainsi :

- six refus de plan streamé sur Undulating (trois routes répétées après édition) ;
- deux refus du contrôleur monolithique avant l'action (même route, deux phases).

Le layout des six plans streamés est valide, et leurs feuilles locales retiennent
des certificats. Leur **union** est refusée par le garde d'incidence d'arête de
GroundTrajectoryConstraint : plus de deux faces sur une arête, ou deux faces
coorientées. Trois petits éventails distincts sont extraits dans `edge-fans.json`.
L'un montre deux triangles presque identiques issus de snapshots différents,
dont un sommet diffère d'une ULP en X. Cela localise le refus ; cela ne prouve
pas qu'une fusion ou un snapping serait sûr. Le garde et les refus restent intacts.

L'attribution utilise un seul objet instrumenté à partir de la source courante,
lié avant l'archive native dans un observateur isolé. Le SDK installé n'est pas
modifié. Le dernier observateur saute volontairement l'exécution des corps :
ses zéros d'arrivée ne doivent pas remplacer le résultat `journeys-baseline`.
Les résultats intermédiaires layout/union/garde, source et commandes sont archivés.

Le premier diagnostic avait enregistré un handler d'action général au lieu du
port public de liens de provider ; ses refus sont conservés, sans les attribuer
au produit. La recette corrigée utilise `registerProviderLinkHandler`. Les erreurs
d'include Windows/WSL et de journal de sonde sont conservées séparément.

Prochaine action : reproduire ces petites géométries sous les contrats d'union,
distinguer superposition de représentations et surface réellement non manifold,
puis corriger le propriétaire commun sans inférer une connexion de la proximité.
Le refus monolithique du contrôleur reste une investigation distincte. Aucun
nouveau passage global, aucune clôture de ticket ou case `remaining` déduits.

`verify.py` vérifie les empreintes et les comptages du diagnostic, pas sa sûreté
physique. `cleanup.json` conserve les suppressions du seul scratch possédé après
archivage ; le profil et les 20 références du précédent lot restent en place.
