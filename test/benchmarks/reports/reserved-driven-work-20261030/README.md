# Travail du mouvement réservé — 30 octobre 2026

ARCH-001/KIN-001, référence `78116e4c`. Le résultat réservé conserve maintenant
les évaluations déjà effectuées par le modèle, même lorsque le candidat est
refusé. Un refus ne rembourse pas le travail et n'autorise aucun mouvement.

## Défaut et correction

`driveMovement` renvoyait son coût même sur refus de commande ou de support.
`executeReservedDrivenMovement` le perdait en construisant son résultat de
refus, puis à nouveau sur refus de réservation après une proposition valide.
Le témoin compte directement les appels à `INavigationMotionModel::step`,
indépendamment du compteur que le résultat déclare.

Les douze variantes reproduisent six pertes par OS : deux refus de commande
à1550 appels, deux refus de support à501 et deux réservations périmées à551.
Le port C reproduit séparément541 appels annoncés comme zéro. Après correction,
les comptes déclarés correspondent tous aux appels mesurés. Les cas refusés
gardent un mouvement invalide, le contrôleur retrouve son progrès initial,
et l'occupation publiée/son horloge ne changent pas.

Le propriétaire réservé copie le coût avant les retours de refus ; il continue
à publier le candidat complet seulement après admission. Cette copie coûte
O(1) temps et mémoire, sans callback, allocation ni évaluation supplémentaire.
Ce correctif ne revendique aucun gain CPU. Les budgets et défauts sont inchangés ;
un consommateur peut désormais comptabiliser le coût réel de ces refus.
Les exceptions gardent leur contrat existant de propagation, sans reçu retourné.

![Coût mesuré et déclaré](outcomes.png)

Sommes lues dans les sorties natives des douze variantes par OS ; mêmes valeurs
Windows/Linux. Le tableau ne mesure ni durée CPU ni réalisation physique.

## Cinq catégories

| Catégorie | Contrôle ciblé par OS |
| --- | --- |
| Commande impossible | Deux translations, modèle sans accélération commandable : refus,1550 appels conservés chacun. |
| Support refusé | Deux translations, modèle sortant du support : refus,501 appels conservés chacun. |
| Admission réservée | Deux réservations périmées :551 appels conservés chacune ; témoin C séparé à541. |
| Zéro travail | Deux prévalidations invalides et deux attentes explicites : aucun appel, progrès/occupation conservés. |
| Admission et consommateurs | Deux mouvements admis à551 appels chacun ; parcours historiques du mouvement, du port C et des trois consommateurs Engine directs. |

Trois implémentations de modèle passent par le même décorateur de fixture ;
celui-ci emprunte le modèle, préserve ses résultats et compte les appels avec
un atomique relaxé, lu après la fin des appels. Le délégué vit plus longtemps
que le décorateur. Aucun compteur persistant n'est ajouté à la production.
Les variantes ne conditionnent aucune décision de production par identité,
coordonnée ou ordre de fixture.

## Propriétaires et validation

Intent, préparation du candidat et certificat de support restent dans leurs
propriétaires existants. Admission et rollback restent dans l'exécution réservée ;
l'hôte garde seul l'autorité d'application. Le coût est un fait de travail,
indépendant du certificat, de la complétion et de l'origine d'actionnement.
Pas de nouveau service, registre, hiérarchie ou chemin concurrent. Le modèle
reste substituable derrière son interface ; le transport ne choisit aucun modèle.

Le scope `driven-work`, combiné à `driven-provenance`, construit et exécute
seulement cinq CTests : mouvement natif, port C, Engine driven, interruption
et trafic composite. Les builds Windows/editor et Linux/editor-headless sont
réutilisés, jobs2, avec leurs outils en cache. Les anciens parcours et assertions
de ces tests passent ; le rouge s'arrêtait aux nouvelles assertions, donc aucune
identité globale des sorties historiques avant/après n'est revendiquée.
Les comptes réellement mesurés des nouveaux cas sont identiques avant/après.

Clang-tidy22 strict et cognitif au seuil25 passent sur les trois unités modifiées,
y compris leur nouveau helper partagé. Clang-format22 passe sur les quatre
fichiers C++. La première revue détectait une initialisation atomique redondante :
diagnostic conservé, corrigé avec l'initialisation par défaut garantie en C++20.
Les neuf tests du seul module Python `test_development_scopes.py` passent sous
Windows ; la sélection réelle des cinq CTests passe sur chaque OS.

La disposition et les déclarations publiques C++/C/Java, le convertisseur C et
le lecteur Java sont inchangés : le champ existant transporte ce coût.
Le témoin C exécute réellement le transport ; aucune exécution Java, Lab,
Studio, Recast ou campagne générale n'est déduite de ce lot.

## Preuves et limites

[Résultats comparés](qualification.json), [entrées qualifiées](inputs.json),
[archives vérifiées](evidence.tar.xz), [manifeste](archive.json),
[stockage](storage.json). Commandes, rouges des deux OS, sources avant/après,
JUnit, stdout et revues sont conservés. Les scratchs Linux sont copiés avec
vérification de leurs empreintes, puis retirés ; aucun SDK ni build neuf créé.

La provenance d'actionnement modèle/parking/action/attente et son application
physique restent à qualifier dans un lot distinct ; ce compteur ne les prouve pas.
Les contacts, autres corps et mutations après publication restent ouverts.
128/222 cases cochées,94 ouvertes,11 tickets actifs : aucune case composite
ou ticket global clos par cette correction bornée.
