# ARCH-001 / PLAN-001 — services d’admission de recherche CBS

Le contexte commun exige maintenant les contrats de travail, coût d’arrivée,
capacité du nœud et existence de conflit. `CbsExecutionAdmission`,
`CbsArrivalCost` et `CbsPointAdmission` ont chacun leur fichier et leur
responsabilité. L’orchestrateur choisit ces services ; les domaines et le moteur
partagé consomment leurs contrats. Préparation **32 → 14**, travail **4**,
arrivée **2**, points **5**, moteur **22**. Aucune recherche ou géométrie copiée.

L’ordre reste exécution configurée, contrôle appelant, callback hôte, quota,
puis incrément unique. Un refus ou une exception ne charge pas le compteur ;
une reprise conserve le travail déjà admis. L’objectif réutilise le début du
repos final, sans confondre arrivée et horizon d’occupation. Le nœud compte les
points sélectionnés et le hold initial des départs différés, par soustraction
bornée. Contrôles, callback, compteur et catalogues sont empruntés pour l’appel,
sous le verrou existant ; quantification/horloge sont des valeurs admises.
Ces services n’allouent et ne publient rien.

Le port commun des conflits certifie leur **existence** : bool pour le domaine
relatif, contact optionnel pour la géométrie ordinaire. Il ne consomme pas le
temps. Les résultats arbitraires convertibles en bool sont refusés par le
contrat. Il ne fusionne pas les contrats de premier contact et de témoin.

## Cinq catégories — Linux x86_64 Clang 22 Release

1. **Contrats et conventions** : deux unités clang-tidy strict propres ;
   nouveaux cas de refus prioritaires, callback avant quota, limite maximale
   sans débordement, compteurs retenus entre services, exception hôte,
   signal runtime modifié, arrivées à égalité malgré holds différents,
   horloges/échelles, coûts nuls/négatifs/NaN/débordés, alternatives et ordre,
   capacité exacte et insuffisante, absence de mutation. Les contrats rejettent
   les formes incorrectes à la compilation. Imports Java, identité RGN,
   racines IDE et diff vérifiés.
2. **CBS et corpus externe : 10/10 puis 17/17.** Oracles finis, domaines
   ordinaires/relatifs, anciens contrats, Recast Dungeon/Undulating, mondes
   édités et deux directions ; catalogues jusqu’à 128 participants.
3. **Consommateurs : 35/35**, puis Java FFM, Spotless, Javadoc et publication
   locale dans le même graphe Gradle. Aucune extension d’ABI ou de mode public.
4. **Studio : 6/6**, avec les cartes existantes et le timeout Volume inchangé.
   Quatre catalogues archivés rejoués : **12/12** dans les deux sens,
   deux refus à **24** et **1 000 000** contrôles, **zéro arrivée**.
   Codes, routes, coûts, compteurs, ressources et certificats physiques sont
   exactement conservés par rapport aux receipts Linux historiques.
5. **Comparatif contrôlé : passed**, 41 métriques exactes sur 26 logs,
   huit alternances après warmup, contrôles référence dans les deux sens,
   seuils historiques **10 % / 5 ms** inchangés. Processus
   **1 227,30 → 1 304,27 ms** ; natif avec lancement
   **1 172,55 → 1 250,87 ms** (**+6,68 %**), MAD **11,67 / 25,53 ms**.
   Le garde borné passe ; aucune accélération ou absence universelle de
   régression n’est revendiquée.

Le premier comparatif est conservé mais n’est pas utilisé pour cette
qualification : le rendu de l’image avait chevauché ses mesures. Le comparatif
final a été exécuté seul, après la fin du rendu. Les deux refus de compilation
initiaux sont conservés ; les fixtures possèdent leurs routes et prêtent leurs
spans, et le contrat commun reconnaît explicitement l’existence bool du domaine
relatif. Les sources finales passent les campagnes ci-dessus.

Référence **a7285dd5**, source/objet/binaires conservés avant modification,
33 entrées modifiées identiques dans la copie WSL avant extraction. Copie WSL
sur c738208c, huit sources finales LF hashées, configuration, producteurs,
logs et rapports archivés. Le [rejeu global 400/400](../historical-replay-20261003/README.md)
sur b89937cf précède ce lot ; aucune qualification globale actuelle.
A11 reste ouvert sur la **composition mémoire**. Les deux catalogues à 24,
l’audit global, GPU, grands groupes Ground et anciens écarts Windows ARM64
restent ouverts. La sécurité des acteurs immobiles après refus ne prouve pas
leur progression.

![Trajectoires natives et refus historiques](catalog-replay.png)

Image inspectée, échelles communes. Rond : départ ; étoile : dernier point.
Vert : arrivé ; orange : attente ; rouge : échec ; gris : terrain d’origine.

`evidence.zip` : **236 entrées**, **5 748 851 octets**,
SHA-256 `88ac4d6afcc9d6686d6d08a03d7bdbf5980b62e2b4f96bb20838414e32deb434`.
CRC, tailles, hashes et contenu relus ; périmètre borné.
