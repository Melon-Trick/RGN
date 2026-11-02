# Libellés explicites du rendu d’acquittement

ARCH-001/KIN-001 — 2 novembre 2026.

Le renderer existant accepte cinq libellés et une légende explicites, pour
réutiliser le même graphique avec d’autres catégories mesurées. Son format de
données, ses comptes et ses axes restent contrôlés. La commande historique sans
options produit un PNG identique octet pour octet ; les données de référence
proviennent de l’archive vérifiée du lot service-observed-completion.

Trois contrôles ciblés sous Linux : défaut historique exact, options CLI rendues
et inspectées, nombre de libellés invalide refusé avant toute écriture. Aucune
suite native/Java/Studio lancée pour ce changement d’affichage. Les commandes,
empreintes d’entrée/source et d’images sont dans qualification.json.
`python -B -X utf8 verify.py` vérifie les preuves retenues.

![Options mesurées](custom.png)

Les barres reprennent les comptes natifs archivés ; seules leurs étiquettes et
leur légende sont choisies par la commande. Ce lot ne qualifie aucune nouvelle
capacité de navigation. Les tickets et remaining128/222 restent ouverts.
