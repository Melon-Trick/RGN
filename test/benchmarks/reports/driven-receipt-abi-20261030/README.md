# Reçu piloté : transport C séparé

30 octobre 2026 — ARCH-001/KIN-001, référence `9ad30275`. Le transport C
expose les faits déjà produits par les propriétaires C++, dans un reçu distinct
des résultats historiques. Ce lot n'ajoute aucun mode de navigation, réglage,
budget ou capacité physique. L'API Java publique et les consommateurs Studio
restent le prochain lot.

## Contrat et composition

ABI 1.141 ajoute trois exports et trois slots en fin de `RgnNativeApi` :
`driven_step_with_receipt`, `driven_reserved_step_with_receipt` et
`engine_driven_step_with_receipt`. La table passe de4640 à4664 octets sur les
plateformes64 bits qualifiées. Les253 autres corps de structures C sont
identiques à la référence ; les550 anciennes affectations de dispatch gardent
leurs symboles. Le nouveau `RgnDrivenStepReceipt` fait48 octets : en-tête,
présence, origine, présence du certificat, réserve et certificat optionnel.
Aucun champ réservé historique n'est réutilisé.

Les anciennes et nouvelles entrées partagent leur implémentation. Le codec
`agents/native_api_driven_receipt.cpp` ne fait qu'encoder les faits fournis par
Motion/Engine. Le contrôleur expose l'origine seule ; Engine transporte aussi
le certificat du segment effectivement préparé. Aucun état, statut ou compteur
ne sert à inventer une origine ou un certificat. La préparation reste Candidate,
le reçu décrit Certificate, les portes natives gardent Admission ; l'hôte
conserve ExecutionAuthority.

Un stockage de reçu invalide laisse toutes les sorties intactes. Un stockage
valide est vidé avant les autres validations/callbacks ; il reste vide sur erreur,
refus ou frame finale inapplicable. Les sorties primaires gardent leur contrat
historique. Le stockage appartient exclusivement à l'appel, y compris durant
les callbacks ; aucun pointeur de sortie n'est retenu. Les durées de vie des
descripteurs d'entrée et callbacks restent celles des contrats existants.
Les extensions au-delà des48 octets connus ne sont pas écrites.

`abi/native_api_driven_dispatch.cpp` assemble les onze anciens ports pilotés et
les trois nouveaux derrière `bindDrivenMotion`. Le dispatch principal garde la
version et la publication par copie bornée. Cette extraction répare le refus
réel du garde de taille602>600 ; aucune limite n'est relevée. Elle ne sélectionne
aucun algorithme. Codec et assemblage sont des fonctions pures à coût fixe O(1),
sans allocation, état retenu ou callback ; les coûts des modèles et admissions
restent chez leurs propriétaires. Aucun gain de performance n'est revendiqué.

## Cinq catégories contrôlées

Le scope explicite `driven-receipt-abi` exécute cinq seuls CTests par OS :
`driven-motion-api`, `java-abi-layout`, `c-api-signatures`, `c-api-v1-7-layout`
et `c-api-exports`. Tous passent sur Windows et Linux. Le seul module Python
`test_development_scopes.py` passe ses dix tests sur chaque OS.

Les variantes contrôlent deux modèles, deux directions et deux translations.
Par OS : huit origines modèle, huit parking hôte, huit attentes réservées,
deux prédictions d'action et un acquittement observé. Les24 paires de résultats
primaires contrôleur ancien/nouveau conservent corps, contrôles, état et travail.
Les certificats d'action sont comparés au segment natif propriétaire, sans
reconstruire leur identité depuis les sorties.

Les96 erreurs de contrôleur, huit suffixes futurs, huit corps Engine masqués,
l'exception du modèle, les refus d'action et le coût réel du refus réservé
restent contrôlés. Les trois exports sont également appelés par la table,
sans imposer une identité de pointeur d'implémentation ; le préfixe4640 et son
canari restent intacts. Les anciennes sorties C sont exactement égales aux
preuves du lot précédent après retrait des seules nouvelles lignes
`C_receipt_`. Les2629 anciennes clés de layout gardent leur valeur, sauf la
taille explicitement étendue de la table ; neuf clés sont ajoutées, aucune retirée.
Les sondes avant sont des binaires de référence en cache, pas une qualification
avant de tous les tests sur les sources courantes.

Le catalogue Java connaît les nouveaux offsets et le reçu. Le main ciblé
`JavaDrivenReceiptAbiTest` exécute le layout natif et l'ancien parcours
`JavaDrivenMotionTest`, par le `nativeTest` Gradle racine, sur chaque OS.
Le minimum du chargeur reste1.140 : aucune API Java publique du reçu ni liaison
des trois nouvelles fonctions n'est encore livrée. Ce succès qualifie le
catalogue et la compatibilité du parcours historique seulement.

Neuf unités passent la revue stricte ; cinq unités de production et trois
unités de test passent la revue cognitive. Le `main` du probe de layout garde
sa complexité héritée29, reproduite avec sa source Git précédente ; ce constat
reste sous ARCH-001/LINT-002. Les neuf commandes d'analyse correspondent aux
flags du graphe CMake finalement enregistré, hors chemin de l'objet de sortie.
Douze fichiers C++ passent le format ; seules les nouvelles plages de l'en-tête
C public sont formatées. Les21 entrées qualifiées gardent leurs empreintes.

## Preuves, échecs et limites

`qualification.json` porte les comparaisons ; `inputs.json` les sources.
`evidence.tar.xz` conserve les journaux et scripts, y compris les échecs :
garde de taille, fixture liée initialement à une conversion privée non exportée,
métadonnée de compilation refusée par Clang et erreurs du wrapper de revue.
La fixture finale utilise une projection locale indépendante ; aucun helper
privé n'est exporté pour les tests. Le refus de cache Gradle dans le sandbox et
le problème d'encodage du wrapper sont conservés, puis corrigés avec le cache
existant et une sortie UTF-8. Les anciens journaux CTest copiés après un échec
de compilation ne sont pas comptés comme des validations courantes.

`archive.json` vérifie les membres par taille/SHA-256 avant retrait du scratch ;
`storage.json` constate ce retrait. Les builds configurés et références actives
restent en place ; aucune copie de SDK ou nouvel arbre de compilation.

![Origines contrôlées par les assertions natives](outcomes.png)

La table compte les assertions d'origine dans les parcours natifs, par OS.
Elle ne mesure ni temps CPU, ni qualité de contact, ni taux de réussite général.

Suite : API Java publique du reçu, puis consommateurs Studio, dans des commits
distincts et avec leurs contrats directs. Contact/parking physiques et parcours
Ground incomplets restent ouverts. Aucun Studio, Lab, Recast, benchmark ou
parcours global qualifié par ce lot. Compteur128/222,94 ouverts,11 tickets actifs ;
aucune case composite close.
