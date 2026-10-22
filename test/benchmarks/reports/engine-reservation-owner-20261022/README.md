# Capture et publication de l'adaptateur Engine des réservations

Qualification bornée du **22 octobre 2026**, depuis `b803c5d1`, sous
ARCH-001/PLAN-001. **78 contrats par OS**, Java/FFM/publication, revue appariée,
comparaison Memcheck avant/après et cinquante rapports Studio par OS. ABI **1.138**, comportement,
configuration, critères d'alternatives et budgets conservés ; aucun ticket clos.

`reconcileReservations` mélangeait capture des observations/intention, files de
destinations privées, préparation de formation, admissions et publication Engine.
`ReservationReconciliation`, privé dans le même fichier, possède ces ressources
pendant le même appel sous `operationMutex`. Il est non copiable/non déplaçable.
Le port statique `ReservationAdmissionPolicy` contraint la signature et le résultat
des producteurs ordinaire et catalogue. L'implémentation est empruntée, sans copie
supplémentaire de callback ni effacement de type ajouté. Aucun fichier de production,
type public, recherche ou ordonnanceur supplémentaire.

| Contrat | Propriétaire et portée |
| --- | --- |
| Intent | Capture ordonnée des bindings, observations, destinations retenues/fournies, paramètres et identités sous le verrou Engine existant. Agent invalide, pending replan en recovery et requête async gardent leurs refus d'origine. |
| Candidate | Vecteurs de requêtes/observations, objectifs de formation et files de destinations privées appartiennent au contexte. `ServicePlanning` conserve les routes et contrôleurs candidats. |
| Certificate | Contrôles de génération et propriétés physiques restent dans les propriétaires de formation, replan/catalogue et admission natifs. L'adaptateur ne fabrique aucune nouvelle preuve. |
| Admission | Port synchrone ordinaire/catalogue ; recovery utilise son service existant. La boucle de formation conserve critères de conflit, limite d'affectations, contrôle partagé et décompte des évaluations. |
| ExecutionAuthority | Seulement après succès natif : observations Engine, pending replan, swaps de destinations et slots. Aucun déplacement de corps ni acquittement physique hôte ajouté. |

Les vues, callbacks et résultats sont synchrones. L'implémentation d'admission ne
retient pas les vues et ne réentre pas dans Engine sous son verrou. Le résultat
typé existant porte le fait de publication/refus ; il ne donne aucun droit de
réessayer hors de la permission de formation existante. La destruction des files,
du travail de formation puis des captures reste sous le verrou ; l'ordre des
allocations non vides est conservé. Les objets vides sont initialisés plus tôt,
sans allocation. Les exceptions et l'attribution héritées restent inchangées.

## Cinq catégories de validation

1. **Contrat et ownership.** Douze étapes appariées Clang22/clang-tidy sur les
   sources de production et de test. Complexité cognitive de l'entrée **56→4**,
   unités extraites **≤10**. Signature statique vérifiée pour le producteur ordinaire
   et les deux adaptateurs catalogue existants. Le corps remplacé est supprimé.
2. **Suite commune avant/après.** Quatre situations dans deux directions et deux
   adaptations, **16 cas permanents** : retarget puis replan/recovery, destination
   finale non finie, dernier binding invalide, requête async en recherche. Les refus
   conservent les deux requêtes/destinations et tous les nœuds des anciens horaires.
   Le préfixe de file préparée est libéré après la destination invalide ; la requête
   async reste en cours et n'est ni remplacée ni exécutée par l'admission collective.
   Un worker réel est suspendu hors verrou par une barrière possédée et libéré par RAII.
3. **Publication, formations et anciens parcours.** Les nouvelles destinations et
   identités apparaissent ensemble après succès ; replan/recovery conservent ensuite
   ces identités. L'ancien contrat d'alternatives refuse le slot occupé avec une
   affectation puis admet et rejoint le slot libre sous permission élargie explicite.
   Les dix anciens cas de callbacks et deux parcours Volume édités sont conservés,
   avec **205 frames par parcours**. Les sorties complètes des deux OS reproduisent
   le test Windows avant extraction, hors le seul champ CPU `replan_ms`.
4. **Ressources et consommateurs — partiel.** Memcheck libère **237 441 allocations**
   et ne retient aucun octet, mais rapporte **huit alertes dans un contexte** de
   valeur indéfinie CBS. Le témoin avant extraction, lié au même noyau natif, et
   le candidat présentent les mêmes alertes, sorties et CSV. Le suivi d'origine
   pointe une allocation de pile dans `prepareCbsSearchRoot`, puis
   `earliestReservationDeparture`. L'[analyse renforcée documentée](https://valgrind.org/docs/manual/mc-manual.html)
   (`--expensive-definedness-checks=yes`) conserve les alertes. **Mémoire non
   qualifiée propre** : ni suppression ni conclusion de faux positif. L'origine
   source/compilation/instrumentation reste ouverte sous ARCH-001/LINT-002/PLAN-001.
   Les **50 rapports Studio par OS** conservent toutes leurs données
   hors neuf noms CPU : configurations, mémoire, trajectoires, refus et arrivées.
   L'ancienne régression de plafond Engine passe ; aucune injection de panne à
   chacune des allocations de destination n'est revendiquée.
5. **Ports et périmètre élargi.** **78 contrats par OS**, scopes `arrival-subregions`,
   `coordination-variants`, `cbs-bounds`, `coordination`, `formations`,
   `query-execution` et extension locale `engine-reservation-adapter` sélectionnant
   l'ancien `rgn.navigation-engine`. Gradle check/nativeTest/build/verifyPublication
   passe par OS. Aucun transport C/Java, schéma, défaut ou identité modifié.

Les deux premiers essais du nouveau fixture, avant extraction, ont été corrigés :
zéro worker ne construit pas un Engine valide ; un horaire atteint la région de
tolérance configurée, pas nécessairement le point exact. Leurs échecs sont conservés.
La première revue a demandé la simplification booléenne et les membres spéciaux
explicites du garde de test ; revue finale après réparation conservée. Le premier
passage Windows a 75/78 passages : trois tests ne pouvaient écrire/remplacer leurs
fichiers sous le Temp du sandbox. Le passage final utilise un Temp privé accessible,
sans changer ces tests ni leurs seuils. Aucune de ces tentatives n'est un passage.

## Preuves

```text
python test/benchmarks/reports/engine-reservation-owner-20261022/verify.py --current
```

`qualification.json` indexe par SHA-256 `evidence.zip` : référence de production,
tests natifs avant extraction, essais négatifs, campagnes officielles/logs/XML,
revue, diagnostics mémoire négatifs et comparaison avec témoin, replays, scripts
et deux sources maintenues. Les scripts supposent
les outils/builds locaux indiqués dans leurs commandes.

Les rapports Studio complets sont reconstruits depuis l'[archive historique du
contrat partagé](../catalog-member-contract-20261022/README.md), référencée par
empreinte, et leur télémétrie CPU actuelle complète. La reconstruction conserve
le contenu JSON ; le formatage brut n'est pas reconstructible.

## Limites et prochaine tranche

Aucune amélioration CPU/RSS ni trace globale d'allocations identique annoncée.
Les quotas gardent leurs portées ; aucun grant global entre opérations ou
renouvellement de crédits ajouté. La table native publiée ne constitue pas une
transaction atomique avec une physique externe.

Priorité : isoler l'origine des huit alertes avec une reproduction minimale et
une compilation instrumentée ; le refactor ne les introduit pas et ne les clôt
pas. Ensuite, capturer la cohorte et l'horloge de tentative dans
`navigation_engine_reserved_traffic.cpp`, derrière son port d'admission existant.
Conserver l'enregistrement d'une tentative avant admission, ses refus/cooldowns
et le transfert après remplacement ; sa sémantique diffère du replan ordinaire.
Les parcours individuel/dense/perturbé généralisés, capacités composées exécutables,
contexte entre opérations et acquittement hôte restent partiels. ARCH-001/PLAN-001
et les neuf grands refus Ground restent ouverts. Le lot fonctionnel ABI1.139 reste
séparé et exclu de ce refactor.
