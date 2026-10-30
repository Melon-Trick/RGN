# Reçu piloté public Java

30 octobre 2026 — ARCH-001/KIN-001, référence `7caff9f4`. Les trois ports C
ABI1.141 ont leurs liaisons FFM et leurs consommateurs Java publics. Les trois
résultats historiques restent identiques, sans nouveau modèle, mode, réglage,
budget ou algorithme natif. Studio et application physique restent à raccorder.

`MovementController.driveWithReceipt`, `reservedDriveWithReceipt` et
`NavigationEngineAgent.driveWithReceipt` renvoient `DrivenStepResult<T>` : le
résultat existant et un `Optional<DrivenStepReceipt>`. Chacune possède aussi sa
surcharge de configuration fluente. `DrivenStepOrigin` transporte les cinq faits
du producteur, sans les déduire du statut ou du travail. Les méthodes existantes
restent sur les ports historiques et partagent les mêmes propriétaires de
marshalling ; elles n'allouent pas le reçu. Les trois records historiques et
leurs constructeurs ne changent pas.

`NativeDrivenReceipt` est le seul décodeur, partagé par contrôleur et Engine.
Le contrôleur ne fabrique aucun certificat ; Engine conserve les trois identités
du segment préparé. Une absence ignore le payload résiduel ; une identité inconnue
échoue explicitement. Le décodage est O(1) en temps et mémoire par valeur, hors
coûts des arenas, modèles, admissions et hôte ; aucun gain de performance revendiqué.
Les projections de résultat sont privées et synchrones, sans callback hôte retenu.

Intent, Candidate et Admission restent natifs ; le reçu rapporte les faits de
Certificate. L'hôte conserve ExecutionAuthority et les obligations de contact,
parking, application et observation. Pas d'état « dernière origine » par agent,
ni cache, retry, crédit remboursé ou autorité supplémentaire. Une frame Engine
masquée ne reçoit aucun reçu applicable, même si elle conserve un corps brut.
Une erreur API/callback propage son exception sans publier de résultat Java.
Les handles, prédicteurs et arenas gardent leurs propriétaires et baux existants.

Le chargeur exige désormais1.141 avant de lier les nouveaux slots. Une JVM
distincte avec la vraie bibliothèque1.140 conservée sous Linux vérifie son refus
avant liaison ; aucune ancienne DLL Windows n'est disponible pour ce contrôle.

Le main Gradle ciblé `JavaDrivenReceiptTest` passe sur Windows et Linux :
huit variantes contrôleur/Engine (deux modèles, deux directions, deux translations),
24 comparaisons contrôleur complètes ancien/nouveau avec progression, huit
comparaisons Engine du corps et de la navigation hors identité de la requête,32 erreurs de temps,
huit échecs de fermeture réentrante puis reprises, huit refus réservés sans reçu,
huit frames Engine masquées et huit certificats Engine exacts par OS. Quatre
parcours d'action arrivent ; quatre interruptions au repos sont acquittées et
annulées. Les16 lignes de parcours et deux lignes de contrôle concordent entre OS.
Le parcours historique `JavaDrivenMotionTest` et le catalogue ABI passent aussi.
Le nouveau `run` est inscrit dans la suite permanente ; la suite entière n'est
pas lancée par ce lot.

La complétion observée peut intégrer le modèle du segment suivant dans le même
tick : les quatre parcours normaux contrôlent alors l'origine modèle et le
certificat suivant. L'origine distincte d'acquittement décrit les quatre corps
au repos des interruptions, sans rappeler le prédicteur. L'assertion initiale
attendait à tort cette origine sur toute complétion ; le diagnostic conservé
montre une arrivée réussie avec une prédiction. Le témoin est corrigé conformément
au contrat natif, sans modifier la production.

Le scope `java-driven-receipt` sélectionne trois seuls CTests : layout, parité
des déclarations et imports Java. Tous passent par OS, ainsi que les onze tests
du seul fichier `test_development_scopes.py`. Le compile Java Gradle garde
`-Xlint:all -Werror`. Les quatorze fichiers Java du lot sont réellement formatés
par une FileCollection vérifiée dans les inputs Spotless ; l'essai initial par
globs absolus ne qualifiait pas cette sélection. Cinq fichiers publics modifiés
passent aussi Javadoc avec doclint/Werror sous Windows, sans Javadoc global.

![Origines comparées explicitement](outcomes.png)

La table compte les assertions d'origine : les20 modèles incluent huit
contrôleurs, huit Engine et quatre pas après acquittement normal. Aucune mesure
CPU, qualité physique ou réussite universelle déduite. `qualification.json`
porte les comparaisons et limites ; `inputs.json` authentifie les16 entrées.

L'archive vérifiée conserve journaux, diagnostics et scripts, dont les deux refus
Python dans le TEMP du sandbox Windows. La reprise utilise un scratch borné du
workspace. Le premier garde et main Linux ont écrit dans le workspace ; les
exécutions Linux suivantes utilisent `/tmp`, copie vérifiée puis retrait avant
sortie WSL. Cette différence de procédure est conservée, sans réécrire les preuves.
`archive.json` et `storage.json` décrivent l'archivage et le retrait du scratch.
Les HTML/assets Javadoc régénérables ne sont pas conservés : leur manifeste
complet, la commande et la sortie doclint restent dans l'archive compacte.
Arbres CMake/Gradle et références restent en place ; aucune copie de SDK.

Suite : consommateur Studio dans un commit distinct, puis capacités physiques
de contact/parking. Aucun Studio, Lab, Recast, benchmark, campagne native globale
ou conformité architecturale globale qualifié ici. Compteur128/222,94 ouverts,
11 tickets actifs ; aucune case composite close.
