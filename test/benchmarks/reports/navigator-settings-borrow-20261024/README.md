# Réglages Navigator : emprunt privé et copie propriétaire

Qualification du **24 octobre 2026**, référence `f44f8f5a`, ARCH-001/LINT-002.
La façade publique conserve sa signature par valeur. Ses deux étapes privées
`Implementation` puis `NavigatorStateMachine` empruntent maintenant les réglages
pendant la construction synchrone. `MovementController` conserve sa copie possédée,
avec le même handle de stratégie. Aucun membre référence n'est ajouté, aucun ancien
constructeur privé concurrent conservé.

Les réglages mesurent160 octets sur les deux plateformes testées et **ne sont pas
trivialement copiables** : le lissage contient un `shared_ptr` de stratégie.
Le changement retire deux matérialisations intermédiaires/transferts de valeur ;
il ne prétend pas supprimer les copies de la façade et du contrôleur, ni copier
ou remplacer la stratégie elle-même. La complexité est commentée au contrat privé :
référence O(1), état temporaire O(S) évité par étape, stockage propriétaire O(S),
S fixe pour ce type. Coûts des agents, construction et handles exclus ; **aucun
gain CPU mesuré ou asymptotique pour ce type fixe n'est revendiqué**.

## Cinq catégories qualifiées

1. **Propriété et composition.** Les réglages de la façade restent un instantané
   possédé, emprunté jusqu'à la copie du contrôleur. Le pipeline de requêtes ne
   fait que retenir ses services à la construction (`noexcept`), sans callback.
   Intentions/requêtes, candidats, certification/admission et autorité du contrôleur
   gardent leurs propriétaires ; leurs corps hors constructeurs sont conservés.
   Aucun événement, algorithme, configuration ou nouvelle autorité ajouté.
2. **Revue stricte.** Deux diagnostics initiaux du constructeur privé sont levés
   (valeur utilisée comme référence et déplacement sans effet). La façade publique
   reçoit une annotation locale motivée pour son ABI par valeur, conservée
   volontairement. Les trois sources `engine/agents` et la régression permanente
   passent Clang22 complet. Les brouillons partiels restent dans les journaux :
   une édition a été arrêtée sur une sélection ambiguë privé/public ; la correction
   finale vise uniquement les deux signatures privées et les transferts.
3. **Compatibilité.** Les193 headers publics et les deux symboles de constructeurs
   publics sont identiques par OS. L'ancien constructeur privé par valeur est
   remplacé par celui à référence constante. Les autres corps de production sont
   conservés par comparaison de tokens. Les bibliothèques changent : aucune
   identité binaire de production revendiquée. ABI C1.139, schéma et baseline164
   inchangés ; signatures/exports C et layout Java sont rejoués.
4. **Consommateurs et durée de vie.** Neuf contrats avant/après Windows/Linux,
   soit36 exécutions : Navigator, Navigator API C/C++, contrôleur, signatures C,
   layout Java, configuration, baseline, exports et ownership des packages.
   144 cas de réglages vérifient lvalue modifiée, temporaire et source détruite
   puis Navigator déplacé, avec entrées valides/invalides ; sorties identiques
   avant/après par OS. La nouvelle régression permanente conserve l'identité du
   backend, sa rétention après reset des sources, son transfert par déplacement
   puis sa libération. Elle passe contre l'ancienne et la nouvelle bibliothèque
   sur chaque OS, sans affaiblir les assertions historiques.
5. **Mémoire.** Huit processus Linux :quatre Memcheck complets,2086 allocations et
   libérations cumulées, zéro erreur/fuite ;quatre ASan/UBSan avec les deux owners
   modifiés réellement instrumentés, ainsi que les programmes de test. Les quatre
   objets instrumentés exécutés, leurs symboles et les recettes sont conservés.
   Les autres objets du SDK restent ceux du Release ordinaire ; aucune qualification
   ASan globale déduite.

Les preuves autonomes, commandes, sources, objets instrumentés, signatures et
journaux sont dans `evidence.zip` :

```sh
python test/benchmarks/reports/navigator-settings-borrow-20261024/verify.py --check-source
```

Ce lot qualifie la construction Navigator et ses contrats de rétention. Il ne
qualifie pas tous les propriétaires Engine, toutes les interfaces du projet ou
un parcours dense généralisé. Aucun nouveau FFM Java, Recast, benchmark ou GUI :
ce refactor ne change pas les algorithmes ni les transitions de navigation.
Les qualifications antérieures restent datées, sans promesse CPU nouvelle.
ARCH-001/LINT-002/PLAN-001 restent ouverts ;remaining120 cochées/102 ouvertes,
11 tickets actifs. Prochaine action :dépendances directes des autres façades Engine,
dont l'inclusion `cstddef` inutilisée dans `navigation_engine_agents.cpp`.
