# Read-set retenu et porte d’application physique commune

Depuis `75f33d3af`, sous ARCH-001/KIN-001, `physics/application.h` extrait la
porte terminale de WorldAttempt : crédit initial, tentative consommée, permission
hôte, validation complète puis au plus une application. Les contrats statiques
séparent validation et opération ; le résultat conserve refus typé ou reçu
original. La validation garde son crédit distinct. Exceptions et effets réels
restent ceux du backend, sans retry, remboursement ou rollback implicite.

WorldAttempt compose cette même porte avec sa branche et son acquittement
existants. Ses champs et l’identité de son variant restent inchangés ; ancienne
implémentation de la porte retirée. La capture de la fixture partagée retient
désormais bindings immuables, source/instant et observations des trois agents,
puis revalide la cohorte avant que SceneJourney ne stage la première force.
Le seul Context continue d’avancer la scène une fois.

## Ressources et autorités

La fixture réserve les métadonnées avant allocation/worker :6560→6912 octets
sur les deux OS, soit **+352 octets préadmis**, sans nouvelle allocation du
read-set. Le payload conserve sa capacité ; le rejeu fermé garde36 crédits.
Aucun champ de production, défaut, budget, API/ABI ou mode public ajouté.
La branche reste à1376 octets et le Context à1408 Windows/1568 Linux.

La porte commune a un coût local O(1), sans allocation ou nouvel état retenu.
Les N observations retenues appartiennent au caller ; revalidation O(N),
hors locks/refcounts/allocations du backend. Staging, solveur, callbacks et
réclamation gardent leurs coûts propres. Ces contrats sont commentés à leur
implémentation ; aucun gain CPU/RSS ou asymptotique annoncé.

Source, bindings, permission et owners sont sérialisés jusqu’au retour. La
capture possède ses commandes/configurations immuables ; aucun emprunt de
World/backend n’est retenu. Ce pas privé ne publie aucun candidat natif, ne
certifie pas une trajectoire sans collision et ne transfère aucune autorité.
L’absence de reçu après exception ne prouve jamais l’absence d’effet physique.

## Qualification ciblée

Onze seuls CTests par OS : branche, cinq scènes partagées et cinq cohortes
historiques. Après réparation des deux seuls includes de fixture, cinq seuls
CTests de scène partagée rejoués par OS. Douze revues strictes/cognitives
qualifiées et six formats ; diagnostics initiaux et quatre revues réparées
conservés. Les autres sources restent exactement celles déjà validées.

**90 cas scriptés par OS** : cinq catégories, deux adaptateurs, trois échelles
et1/3/6 corps. Succès, source périmée, permission refusée, exception originale
de validation et exception d’application après effet de fixture. Consommation
et coûts conservés ; toute seconde demande refuse sans query ou application.

**120 cas Jolt par OS** : cinq catégories ×24 variantes existantes.24 vrais
Updates après revalidation entière ;96 refus (politique source, permission,
horloge, quota) gardent tous les octets du solveur et les observations sans
staging ou Update.120 doubles appels sont refusés. Les captures consomment360
crédits, application/validation168, doublons120 ; rien n’est remboursé.

Les anciennes sorties de la [référence conservée](../cohort-capture-composition-20261102/README.md)
sont exactes, hors seule taille des métadonnées de fixture explicitement mesurée.
Aucune métrique CPU, taille de production ou ressource supplémentaire normalisée.
Les120 captures fermées/3840 frames détachées historiques restent actives.
Les helpers de frame capturée sont regroupés dans le support Jolt d’observation
existant ; valeurs/calculs et contacts restent identiques. Aucun test Java,
Studio, benchmark ou campagne globale sans rapport.

![Applications et refus mesurés](application.png)

Crédits de la table = opération d’application et validation effectivement
atteinte, par cas. Capture3 et doublon1 sont comptés séparément. Chaque
catégorie contient24 cas ; seul le succès avance le solveur.

## Suite et limites

Raccorder les candidats/certificats natifs à cette application partagée puis
leur publication/acquittement collectifs. Les nouveaux témoins qualifient un
pas privé, sans généraliser des parcours Service complets ou contacts denses
autorisés. Les bindings de cette fixture restent immuables ; une configuration
hôte modifiée exige une nouvelle autorisation/tentative. Le Context public
reste mono-agent, son refus des corps supplémentaires reste actif.
ARCH-001/KIN-001 ouverts, remaining128/222 et11 tickets actifs.

## Rejeu et stockage

`python tools/test/development.py --build build/Windows/editor --scope lab-shared-scene --scope lab-physics-branch --scope lab-physical-cohort --path test/lab/src/physics/application.h --jobs 1 --output build/application-check`

Linux réutilise `build/Linux/editor-headless` avec sortie `/tmp` copiée après
fermeture. Sources, commandes, sorties, rebuilds réels et revues sont dans
`evidence.tar.xz`, indexées par `archive.json`. Vérification sans rebuild :
`python test/benchmarks/reports/cohort-source-application-20261102/verify.py`.

Scratch possédé plafonné à16 Mio, aucune copie de SDK/binaire ou nouveau
worktree. Chaque fichier est vérifié avant retrait du scratch. `storage.json`
borne le relevé final Linux à son absence courante ; il ne prétend pas établir
la rétention historique de tous les `/tmp` disparus entre invocations WSL.
