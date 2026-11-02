# Contacts physiques dans une scène commune

Sous ARCH-001/KIN-001, depuis `f8065c1c2`, le nouveau test Lab
`rgn.lab-shared-scene` qualifie des contacts entre **trois agents dynamiques dans
un même solveur**. Cinq CTests distincts : face-à-face, croisement, dépassement,
blocage par un corps au repos et face-à-face au sol. Ce témoin complète les
cohortes précédentes, qui utilisaient des Worlds indépendants.

Chaque situation varie trois échelles, une rotation de 90°, deux ordres de
création des corps supplémentaires et sphère/capsule : 24 variantes. Les trois
masses sont distinctes. Chaque variante est exécutée avec les collisions entre
agents activées, puis désactivées par un filtre de groupe ; les contacts avec le
terrain restent actifs. Le contrôle sans collision ne peut pas qualifier le
contact partagé : zéro paire en contact et réponse physique différente.

## Ce qui est effectivement vérifié

Par OS : **120 paires contrôlées, 240 scènes, 15 360 vrais Updates**. Chaque scène
effectue 64 pas de 1/32 seconde. Toutes les variantes couplées ont des contacts
entre agents et un écart de réponse final supérieur au témoin minimal de fixture ;
tous les contrôles ont zéro contact entre agents. La situation au sol observe
aussi le terrain dans les deux contrôles. Les poses/vitesses de chaque corps sont
finies après le retour de chaque Update.

Le listener de pas constate le même solveur, le même intervalle et un seul pas
de collision first/last par application, sous le nombre historique de collision
steps égal à 1. Les commandes des trois corps sont préparées avant staging. Les
deux forces supplémentaires utilisent le servo pur existant ; l’application
primaire de production stage son agent/obstacle puis appelle le vrai Update une
fois. Le reçu primaire conserve phase, intervalle et observation réels.

Un essai par situation conserve le refus **`unsupportedSource`** de la branche
historique face aux corps supplémentaires. Construction du worker et capture
consomment deux crédits ; libérer mémoire/instance ne les rembourse pas. Aucun
fallback, rejeu, plafond ou défaut augmenté.

Les cinq seuls CTests passent sur Windows/Linux. La nouvelle unité C++ passe
revues stricte/cognitive et format. Les premiers builds refusent une promotion
implicite float/double ; la première revue refuse aussi includes/initialisations
redondants. Ces preuves et les snapshots initiaux sont conservés ; le même build
est réutilisé après correction, avec rebuild réel du nouveau fichier.
Le premier build Linux, reconfiguration comprise, coûte 611 secondes ; le build incrémental
réutilise sa configuration ; aucune conclusion CPU ou optimisation annoncée.

## Ownership et limites

La fixture possède les corps supplémentaires, leurs commandes et le listener
emprunté ; elle retire ce listener et détruit les corps avant le Context/backend.
Les propositions du servo sont des valeurs sans autorité. Le seul Context avance
la scène ; aucune commande secondaire ne fait d’Update. Le listener ne navigue
pas, ne modifie pas les corps et ne réentre pas dans le propriétaire. Ses faits
atomiques sont lus après la jonction des jobs.

Le Context et la branche de production restent mono-agent : **ce lot ne livre
pas de candidat collectif natif, capture multi-agent, certificat de trajectoire,
publication coordonnée ou arrivée multi-agent**. Les compteurs historiques
obstacle/terrain ne sont pas utilisés comme compteur de contacts entre agents ;
les paires sont observées directement dans le solveur. La capture commune et
son read-set complet restent à extraire/qualifier avant ce raccord. Perturbations
actives, parités C/Java/Studio et parcours collectifs complets restent ouverts.

Les six propriétaires physiques de production sont identiques au parent ; leurs
sources/hashes sont conservés. CMake ajoute seulement le nouveau target et ses
cinq tests, sans modifier les anciens blocs. Pas de rejeu Native/Java/Studio ou
de benchmark sans rapport pour cet ajout de test. Le nouveau target ne dépend
pas du vaste consommateur de branche ; son scope de campagne est conservé dans
les preuves. Compteur global inchangé :128/222 et11 tickets actifs.

## Preuves et stockage

![Contacts et réponses mesurés](contacts.png)

Légende : contacts = nombre cumulé de paires en contact sur les pas ; delta =
somme des écarts des poses finales couplées/contrôle, divisée par l’échelle.
Minimum sur 24 variantes par situation. Aucune égalité numérique entre ABI ni
borne générale de sécurité/progrès revendiquée. Figure issue des sorties natives
via `tools/visualization`, puis inspectée.

Les commandes explicites, échecs initiaux, sources, sorties et revues sont dans
`evidence.tar.xz`, indexés dans `archive.json`. Scratch borné à 8 MiB, vérifié puis
retiré ; builds configurés et nouveau binaire de test conservés, aucune copie
SDK/worktree. Aucun writer ajouté au runtime. `storage.json` détaille le retrait.

Vérification indépendante sans extraction/rebuild : `python verify.py`.
