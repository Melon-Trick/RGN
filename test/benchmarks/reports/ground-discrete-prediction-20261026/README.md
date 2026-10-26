# Prévision du suivi discret Ground

Base `ce372c9f` ; KIN-001/STREAM-001/REG-002/ARCH-001. Sous Windows et Linux, les deux
refus monolithiques établis avant action sont corrigés : **2/2 arrivées par OS**, une
action exécutée/acquittée par parcours, avant et après édition d’Undulating.
Chaque parcours passe d’un refus au 1 395e appel à une arrivée en **4 641 appels**,
à 0,243 m de l’endpoint résolu, sous la tolérance conservée de 0,25 m.
Les deux OS donnent les mêmes résumés de ces parcours. Ce rejeu ciblé ne
requalifie pas les 43 anciens parcours sur le nouveau SDK.

## Cause commune et architecture

Le contrôleur ignorait le budget public de prévision lorsque son plan conservait
un corridor discret après refus de fitting. Un pas géométriquement valide pouvait
alors mener à un état dont le prochain pas violerait support et dynamique.
La capture est encore supportée à environ 299,94 mm de sa surface, près de la
bande retenue de 300 mm ; cela ne prouve pas l’existence d’un prochain pas physique.

Le même propriétaire `MovementController::permitsPrediction` applique maintenant
la stratégie configurée à tout plan disposant de support retenu. Une prévision
refusée ne peut plus être contournée en rejouant le même suivi discret comme une
anticipation de courbe : seuls les plans ajustés ont cette anticipation. Le
freinage certifié existant conserve ses contrôles et son rollback.

Intent reste la configuration publique, Candidate le pas privé, Certificate le
préfixe et les contrôles géométriques/dynamiques, Admission le commit du checkpoint
local, ExecutionAuthority le contrôleur/Engine existant et l’intégrateur hôte.
Aucun nouvel orchestrateur, mode, ABI ou algorithme Java. Les prévisions ne publient
pas de mouvement, n’intègrent pas l’hôte et ne remboursent pas les callbacks.
Pour N pas configurés, la stratégie garde O(N) appels au noyau et O(1) checkpoint ;
les coûts propres de géométrie, callbacks, allocation et restitution sont exclus.
Ce correctif utilise un budget auparavant ignoré ; aucun gain CPU n’est revendiqué.

## Cinq catégories ciblées

1. **Rouge puis vert.** Réduction à une cellule, 19 sommets, 22 triangles et
   31 points. L’ancien suivi refuse après 15 appels depuis l’observation capturée ;
   le prototype rejoint l’endpoint. Le test permanent échoue avant intégration.
2. **Variations et budgets.** 48 variantes passent par OS : deux stratégies,
   trois échelles, quatre rotations et deux positions d’origine. Chaque pas vérifie
   le même support et les limites vitesse/accélération/freinage/jerk. Les commandes
   et le progrès de la fenêtre réutilisée concordent avec la prévision ordinaire.
   Quatre contrôles d’horizons 0/1 gardent les commandes et le refus réactifs.
3. **Consommateurs directs.** Cinq contrats natifs passent par OS. Le contrat historique `movement-controller` passe,
   avec ses courbes, refus et rollbacks ; `motion-route`, `action-lifecycle` et
   `intent-controller-capture` passent. Le certificat Ground passe dans le lot
   d’extraction associé. Aucune campagne Java/Studio/CBS ou benchmarks sans rapport.
4. **Carte externe concernée.** Undulating avec liens, 64 paires dans les deux sens,
   puis édition : 256 comparaisons et 85 535 points contrôlés restent sans perte,
   hors-support, malformation ou erreur. Les deux parcours Engine corrigés gardent
   leur action explicite. Hôte cinématique : rayon nul/hauteur 2 sur bake .6/2,
   propositions en 32 pas puis acquittement. Aucun contact Jolt certifié.
5. **Revue et mémoire.** Trois unités Clang 22 sans diagnostic après correction
   de quatre imports du test. Memcheck de la feuille réduite sous Linux :
   **47 303 allocations/libérations, zéro erreur/fuite**, 11 681 276 octets cumulés.
   Cette sonde lie l’objet de prévision courant avant l’archive SDK en cache ;
   elle ne qualifie pas le SDK Linux installé.

![Observations et arrivées ciblées](qualification.png)

Orange : observations avant refus ; bleu : observations corrigées, même échelle.
La figure représente les observations Windows, identiques sur ce rejeu Linux.
La hauteur est un diagnostic visuel calculé sur les triangles natifs via le helper
`tools/visualization`, pas un nouvel oracle de certification. Les barres décomptent
les deux parcours ciblés, sans confondre durée et vitesse de calcul.

## Reproduction et limites

`evidence.zip` conserve recettes, sources réduites, logs natifs et rapports ciblés ;
`qualification.json` fixe leurs identités. `verify.py` contrôle l’archive et les
résultats retenus ; `--check-source` ajoute les empreintes du code courant.

La construction finale des cinq contrats du SDK Linux **passe** : build
1 086,73 s, tests 10,33 s, total 1 100,11 s. Il s’agit de l’arbre configuré
courant, sans qualification d’installation ou de publication. Les deux parcours
Engine Linux sont ensuite rejoués et passent, comme sous Windows. Les délais
initiaux de 180 et 600 secondes se produisaient dans la reconfiguration, avant
compilation ; ils ne sont pas transformés en passages. Une trace diagnostique partielle a identifié le
coût des métadonnées/résolution des includes, puis a été arrêtée avant son cap.
Son brut temporaire a disparu à l’arrêt de WSL : aucune qualification ou trace
reproductible complète n’en est déduite. Les rapports suivants sont copiés avant
la fin de la session Linux. Même arbre, aucune copie de SDK/source par reprise.

Le préfixe est fini, sans garantie universelle de progression ni simulation des
contacts/actions hôtes. Les défauts, budgets, refus et politique choisie restent
conservés. Continuité physique, mutations et autres domaines restent suivis.
**remaining : 123/222 validées, 99 ouvertes ; aucun ticket global clos.**
