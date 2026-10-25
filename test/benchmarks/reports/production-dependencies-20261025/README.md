# Dépendances directes de production

Sous LINT-002/ARCH-001, le 25 octobre 2026, base `a6d1c09e` : **25 diagnostics
dans 21 sources** sont levés en retirant 12 imports inutilisés et en ajoutant
11 imports vers les déclarations propriétaires. Aucun corps, commentaire métier,
contrat public, mode, défaut, budget ou assertion n'est changé. Le commit
intermédiaire de stockage ne modifie pas ces sources.

Les propriétaires ajoutés sont les contrats existants : données `Vec3`, requête
stationnaire, capacités de prévision, vue de routes réservées, composition du
budget CBS et clé/sentinelle de frontière incrémentale. `<optional>` déclare le
type standard utilisé. Les consommateurs n'acquièrent ni implémentation concrète
supplémentaire ni nouveau service. `changes.json` dans les preuves détaille les
symboles et leurs déclarations propriétaires.

## Quatre catégories de validation

| Catégorie | Preuve conservée |
| --- | --- |
| Dépendances et fidélité | 21 sources avant/après, 25 diagnostics bruts du relevé complet, changements d'imports exacts et toutes les lignes significatives hors imports identiques. |
| Analyse stricte | 21 unités configurées passent Clang 22 avec la politique du projet inchangée ; aucune nouvelle exemption et retrait des `-Wno-error=` dans les recettes de ce contrôle. |
| Identité et frontières | 42 objets affectés identiques ; les deux archives natives complètes et leurs 427 membres par OS sont identiques. Les 193 headers publics et trois fichiers de configuration gardent leurs hashes. |
| Consommateurs | Neuf contrats natifs/ABI/gardes par OS, puis Gradle `check`, `nativeTest` FFM et publication Maven locale passent sous Windows/Linux dans leurs arbres existants. |

La DLL Windows est reliée de nouveau. Son hash diffère et ses anciens octets
n'avaient pas été retenus : la cause exacte de la différence n'est pas prouvée.
Ne pas la présenter comme identique. Les contrats d'exports, ABI et FFM passent.
Les bibliothèques partagées Linux conservent leurs identités. L'identité des
archives natives permet de conserver les campagnes de navigation/CPU précédentes
dans leur périmètre daté ; aucune campagne de benchmark inchangée n'est répétée.

## Composition et limites

Les cinq rôles gardent leurs propriétaires : réglages/intention publics,
producteurs de candidats, vérifications de prévision, admission des réservations
et contrôleur d'exécution. Les nouvelles dépendances explicitent les contrats
déjà utilisés ; aucun transfert d'autorité, callback, événement, emprunt, allocation,
travail ou publication n'est ajouté. Les stratégies restent sélectionnées par
leur composition existante. Aucune optimisation CPU ou qualification globale
de l'architecture/GUI n'est déduite de ce lot.

Le [relevé complet de départ](../native-static-inventory-20261025/README.md)
reste rouge : 65 fichiers. Les 21 sources ciblées passent maintenant ; les
**44 autres refus de cette base**, les sources non configurées et les portées
Windows/Studio/Java de l'analyse statique ne sont pas qualifiés ici. Ne pas
transformer cette soustraction en résultat d'un nouveau scan global. Les cinq
autres sources de production demandent une revue conditionnelle Vulkan, puis
des branches/liaisons ; les 39 fixtures exigent de préserver leur intention.
Les tickets et `remaining` restent ouverts : **120 validés / 102 ouverts**.

```text
python test/benchmarks/reports/production-dependencies-20261025/verify.py
python test/benchmarks/reports/production-dependencies-20261025/verify.py --check-source --check-build
```

La seconde commande dépend du checkout et des deux arbres de build au moment
qualifié ; son refus après d'autres changements ne réfute pas la preuve datée.
Le ZIP de 310 Ko est publié par le propriétaire `campaign.evidence`, sans copie
complète de SDK. Les diagnostics de préparation de l'inventaire d'objets sont
également conservés ; ils précèdent toute modification des sources.

Le reçu `changes.json` calcule les hashes avant en normalisant CRLF vers LF ;
le snapshot et l'inventaire antérieur gardent au contraire les hashes bruts.
Quatre anciennes sources étaient en CRLF. La première préparation du vérificateur
confondait ces deux encodages et a refusé le lot ; la vérification distingue
maintenant explicitement les deux, sans modifier les octets des preuves ni
relancer les compilations. Le [diagnostic conservé](verification-preparation.json)
contient les quatre paires de hashes.

Après vérification de l'archive et des identités, 42 anciennes copies d'objets
et le staging exact sont retirés : [17 468 935 octets Windows](retirement-windows.json).
Les deux scratchs `/tmp` terminés sont comparés intégralement à leurs miroirs
conservés puis retirés : [553 133 octets Linux](retirement-linux.json).
Les SDK courants et sources en attente restent en place ; aucune contraction
du VHD WSL n'est déduite. Le [script borné Linux](retire_linux.py) conserve la
vérification des processus et des chemins.

[Qualification](qualification.json) · [Preuves](evidence.zip).
