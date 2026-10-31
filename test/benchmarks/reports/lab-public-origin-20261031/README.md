# Consommateur physique Lab du reçu public

31 octobre 2026 — ARCH-001/KIN-001, référence `1389f88f`.
Le contrat agent/body incluait encore `driven_step_origin.h`, supprimé lors
du passage au contrat public. La compilation ciblée reproduit cet oubli sur
Windows et Linux. La correction utilise `NavigationDrivenStepOrigin` et la
surcharge publique de `driveMovement` ; le répertoire interne Engine est retiré
des includes de la cible Lab.

Les assertions, modèles de fixture, seuils, intervalles et contrôles physiques
restent conservés. La comparaison du texte de la fixture accepte seulement les
substitutions d'API, l'ordre des includes et le formatage. Aucun code de production,
défaut, budget, résultat public ou ABI ne change. Le test permanent existant est
la régression rouge/verte ; aucun accès privé de compatibilité n'est réintroduit.

## Qualification ciblée

Un seul CTest `lab-agent-body` est exécuté par OS, via le scope homonyme de
`tools/test/development.py`, dans les deux builds configurés existants.
Les142 lignes natives de chaque OS sont exactement égales à leurs sorties
historiques conservées dans le lot `driven-origin-20261030`. L'archive historique
et les membres comparés sont authentifiés avant lecture ; ce rejeu ne qualifie
aucun autre contrat de ce lot antérieur.

![Contrats physiques conservés](outcomes.png)

Chaque ligne donne les cas exécutés, sans établir une capacité universelle.
Les54 réalisations du modèle libre gardent33 contre-exemples à la réinjection
de sa réponse dans un second servo. Les cinq catégories de parking gardent
18 variantes chacune, dont18 captures que les contrôles retenus seuls ne savent
pas réaliser. Les18 parcours corporels historiques,576 observations de maintien
et72 refus d'intervalle restent contrôlés.

Les commandes de compilation réellement générées sur les deux OS ne contiennent
plus le répertoire interne Engine. La revue stricte et cognitive de l'unité
agent/body, ses headers possédés inclus, passe sous Linux ; le seul header
modifié passe le contrôle de format22. Le manifeste conserve19 inputs pertinents.
L'essai Windows initial sans le répertoire MinGW dans PATH échoue sans diagnostic
du compilateur ; son log est conservé. La reproduction explicite puis le passage
utilisent le MinGW configuré, sans modifier le cache ni reconstruire un SDK.

## Architecture et limites

Intent reste porté par la configuration et les observations de fixture ; Candidate
et ses faits sont produits par le contrat Motion public. L'oracle whole-space
de fixture ne certifie ni terrain ni contact. Admission native garde ses refus,
et World reste l'unique ExecutionAuthority des vrais pas Jolt. Aucun reçu ne
devient une commande, une capacité de parking ou une autorisation de réexécution.

SOLID : le consommateur dépend maintenant du contrat public possédé par Motion,
avec les mêmes garanties de résultat, exception et compte de travail. La
composition de fixture sélectionne ses modèles ; aucune implémentation, branche
de domaine, hiérarchie ou autorité supplémentaire. Aucun gain CPU revendiqué.

Suite : réalisation physique des capacités de contact/parking dans les
propriétaires existants. Les refus Ground et le raccord libre expérimental restent
ouverts. Aucun parcours Ground, LabRunner, Studio, Java, Recast, benchmark ou
passage global n'est déduit. Compteur **128/222**,94 ouverts,11 tickets actifs.
Les preuves vérifiées sont conservées dans `evidence.tar.xz` ; le bilan
`storage.json` décrit le retrait du seul scratch, builds et références préservés.
