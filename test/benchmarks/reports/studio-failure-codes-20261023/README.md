# Causes typées des rapports Studio — 23 octobre 2026

ARCH-001, base `b491dafe`. `RunFailureCode` possède une seule identité : les
producteurs connus utilisent `RunFailureKind`, les diagnostics extensibles passent
par `fromExternal`, et les rapports écrivent le nom historique. La continuation
diagnostique utilise `is(stalled)` ; le texte explicatif ne décide pas de la cause.
Les noms externes correspondant exactement à une identité connue gardent cette
identité ; les autres restent inconnus, avec leurs octets intacts. Aucun registre
extensible d’action ou de plugin n’est fermé.

Cinq catégories qualifiées :

1. Contrat de valeur permanent : 42 noms historiques indépendants, deux
   producteurs substituables (enum et texte externe), prédicats croisés, copie,
   transfert et ownership ; sept inconnus dont casse, suffixe, UTF-8, nom long
   et zéro embarqué. Identités enum invalides refusées.
2. Comparatif natif : 392 reçus avant/après identiques par OS sur identité,
   continuation, erreurs, verdicts et tailles. `RunFailureCode` conserve la taille
   et l’alignement de `std::string`, `RunFailure` ceux de l’ancien agrégat.
   Memcheck Linux : 691 allocations libérées, zéro erreur/fuite sur ce probe.
3. Revue des consommateurs : 13 fichiers de production conservent leurs tokens
   après expansion explicitée de la frontière de valeur ; le nouveau type est
   qualifié séparément par les contrats ci-dessus. Première erreur enregistrée
   conservée ; publication, observations et autorité restent dans leurs owners.
4. Rejeux : 52 contrats Windows avec desktop/commandes GUI de cohorte, 51 Linux
   headless ; actions, réservations, modèles, rapports, corps, scènes et gardes.
   Les deux compilations intermédiaires refusées sont conservées : trois causes
   de producteurs supplémentaires, puis import manquant dans la fixture ; réparées
   avant ces validations finales. Aucun passage n’est attribué à ces tentatives.
5. Historique : 131 rapports de formations par OS identiques octet par octet hors
   neuf champs CPU existants, dont 56 intégralement identiques par OS. Sources,
   scènes/rapports bruts, reçus, scripts, politiques et logs restent dans l’archive.

Ce lot ferme la dette de typage signalée, après séparation des clés et libellés
qualifiée dans le [lot précédent](../studio-layer-identity-20261023/README.md).
Le champ texte libre de `RunFailure` et les décisions par comparaison de chaînes
sont remplacés, sans façade de compatibilité implicite. Les valeurs purement
calculées n’introduisent ni hiérarchie virtuelle ni événement par comparaison.
Le prédicat connu conserve O(L) temps/O(1) mémoire auxiliaire ; l’énumération
complète coûte O(K·L), K causes et L octets, sans cache retenu. Les coûts
allocation/construction/libération restent exclus de ces comparaisons.

SDK natif/C, Java, ABI1.138 et configuration inchangés ; gardes rejoués,
pas de nouvelle campagne Java FFM ni de benchmark CPU. Les politiques omises
historiques restent une dette distincte. ARCH-001/PLAN-001 restent partiels,
les neuf grands refus Ground restent ouverts. Aucun nouveau mode ou algorithme
fonctionnel n’est intégré dans ce lot.

`python verify.py --current` contrôle les preuves et sources de ce lot.
