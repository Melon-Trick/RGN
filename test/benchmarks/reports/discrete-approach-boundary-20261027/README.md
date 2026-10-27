# Approche ancrée sur le chemin discret

Base `920e737e`. La cible mobile de prévisualisation ne constitue plus à elle
seule un point où freiner. Sur les droites natives de 6 m à 2 ou 49 points,
portée 0,25 m et ralentissement 2 m, la croisière passe d'environ **0,5 à 2 m/s**,
et l'arrivée de **398 à 145 pas** (12,44→4,53 s physiques). Les limites utilisateur,
la certification et les budgets restent inchangés. Aucun gain de calcul CPU annoncé.

**Qualification du composant seulement.** Trois contrats directs par OS passent,
mais le rejeu Recast ciblé reste à **2/4 arrivées**, avec deux immobilisations
après action également reproduites par les objets parents. KIN-001/ARCH-001/
REG-002 restent ouverts ; compteur inchangé, **125/222 cochés, 97 ouverts**.

![Vitesses des commandes natives](speeds.png)

Orange : référence ; bleu : candidat ; pointillés : vitesse maximale utilisateur.
Mêmes axes, temps physique et configuration réellement exécutée. Les vitesses
proviennent des commandes natives retenues, sans navigation recalculée en Python.
Figure générée par `tools/visualization/render_tracking_speed.py` puis inspectée.

## Contrat et propriétaires

`TrackingIntent` porte une `TrackingApproach` optionnelle : distance de frontière
et ralentissement du profil utilisateur. Le producteur discret garde le premier
corner non consommé, les changements de métadonnées et l'endpoint ; les subdivisions
colinéaires compatibles ne créent pas d'arrêt. Une visibilité raccourcie, un rejoin
ou une limite de prévisualisation ordonnée conservent leur borne précédente.
La borne ne descend pas sous celle de l'ancienne cible mobile. Un raccourci visible
ne prouve pas à lui seul que l'élan puisse franchir un corner.

Projection publique et préparation privée partagent un seul noyau. Le booléen
privé sélectionne les métadonnées retournées, sans modifier la géométrie ou créer
un mode utilisateur. Le contrôleur consomme la borne, puis applique ses filtres,
certificats et transactions existants ; le producteur courbe reste neutre sur cette
borne supplémentaire. Source/oracle empruntés synchrones, aucune autorité transférée,
nouveau callback, cache, allocation ou état retenu. Ce calcul n'est pas un certificat.

Pour K points jusqu'à l'horizon de ralentissement, préparation O(K), mémoire
auxiliaire/retenue O(1). K est borné par le suffixe de source ; les crédits de
raffinement de visibilité ne sont pas réinterprétés comme un quota géométrique.
La projection publique ne demande pas ce balayage. Aucun réglage ni epsilon ajouté.
La méthode privée ajoutée au header ne change ni signatures publiques ni champs ;
tailles follower/contrôleur **360/752 octets** conservées sur les deux OS.

## Cinq catégories de preuves ciblées

1. **Rouge/vert permanent.** Le test ciblé de croisière refuse l'ancien SDK.
   216 variantes passent : 2/49/385 points, trois échelles, sens/repères,
   stockage possédé/partagé et trois raffinements. Les deux frontières fixes
   (endpoint et pli ordonné) passent ; le producteur précédent sans ces faits
   échoue sur la régression finale. Les 384 préparations antérieures conservent
   géométrie, curseur et nombre d'appels oracle ; 192 variantes courbes restent passantes.
2. **Physique réelle.** 576 nouveaux parcours par OS : trois supports (libre,
   virage sans marge du centre, virage plus large), trois densités, deux échelles,
   plans horizontal/vertical, deux sens/cadences/portées et prévision désactivée/
   par défaut. Dérivées réellement appliquées, limites sans epsilon, corps balayé,
   croisière et arrivée au repos vérifiés indépendamment. Les 96 anciens parcours
   discrets avec 192 arrêts/reprises passent aussi. Seuls path-following,
   movement-controller et controller-lookahead linéaire sont sélectionnés.
3. **Observations et consommateurs.** 64/64 parcours comparatifs par OS :
   17 922→12 142 commandes, 24 parcours discrets modifiés. Les 32 ajustés et
   512 observations publiques restent bit à bit identiques séparément par OS.
   Flux Windows originaux conservés ; décodage contrôlé de la traduction CRT
   LF/CRLF. Diagnostic physique complémentaire : 144/144 parcours avant Linux,
   puis 144/144 par OS, croisière 2 m/s sur toutes les droites. Le même programme
   utilise des helpers de fixture dont les fonctions exécutées sont conservées ;
   le fichier inclus a été étendu par les nouvelles régressions permanentes.
4. **Revue et mémoire.** Quatre unités strictes passent. Memcheck du follower :
   5 635 allocations/libérations, 12 923 590 octets cumulés, zéro erreur/fuite.
   Les nouveaux helpers sont sous cognitif 25 ; le noyau hérité passe de 99 à
   105 avec la composition des métadonnées, dette de découpage explicite. La
   fixture héritée `semanticBoundaryRefusals` reste à 59. Aucun seuil ni diagnostic masqué.
5. **Coût contrôlé.** Trois seuls benchmarks concernés, huit triplets chacun,
   références stables, mêmes workloads/objets et politiques fonctionnelles,
   ressources et temps : navigation-engine 33,021070→32,367102 ms sous 38,021070 ;
   avoidance 58,965763→59,533784 sous 64,862339 ; path-following
   85,512173→86,006656 sous 94,063391. Tous passent. Pas de campagne Java,
   Studio, GPU ou benchmark sans rapport. Pas de nouveau profil CPU global.

## Rejeu Recast ouvert et prochaine action

Une seule paire historique d'Undulating est rejouée, deux sens, avant/après
édition. Les deux parcours sans action arrivent en 832 pas. Les deux parcours
avec action restent en état `moving` à la borne de 16 384 pas, action exécutée et
acquittée une fois, à 15,0156965 m du but. Le même résumé est obtenu avec trois
objets de suivi parents et leurs deux headers dépendants devant le SDK courant :
**diagnostic causal, pas qualification d'un SDK parent complet**.

Le pas sans mouvement à l'indice 2 958 correspond à l'entrée normale en action.
Le classer comme refus était une erreur du premier programme de capture ; ses
sorties restent conservées comme diagnostic invalide. La capture pertinente est
ensuite : segment 1, suivi discret, marge 0, vitesse/accélération nulles,
commandes valides nulles. [Observation](post-action-observation.json) et
[feuille native](post-action-leaf.json) conservent le redémarrage à isoler.
Hôte cinématique, rayon 0/hauteur 2 sur bake .6/2, propositions d'action en 32 pas
et acquittement explicite ; aucun contact physique hôte certifié.

L'ancien résultat à 4 641 pas reste une preuve datée. Ce lot ne transforme pas
ces deux immobilisations en arrivées, n'en attribue pas encore la cause et ne
qualifie pas les enveloppes/jerk/actions globalement. Prochaine action : réduire
la pose et le support conservés, puis examiner les premiers pas/prévisions et
la frontière d'acquittement, sans rejouer le corpus entier.

Le premier essai d'approche après la cible visible produisait six refus sur
144 parcours : exclu, binaire et sorties conservés. La reprise de son exécutable
sans PATH n'avait pas démarré ; le replay avec runtime correct conserve les
six refus. Le premier driver avait perdu le stdout de cet essai après assertion,
le replay est identifié comme tel. Aucun de ces diagnostics ne remplace les passes finaux.

## Vérification et rétention

`evidence.zip` conserve recettes, entrées, sources avant/après, essais exclus,
rapports et flux. [qualification.json](qualification.json) fixe les identités.
Vérifier sans rebuild ni nouvelle mesure :

```text
python test/benchmarks/reports/discrete-approach-boundary-20261027/verify.py --check-source
```

Le vérificateur annonce le passage du composant **et** les deux immobilisations
Recast ouvertes ; il ne produit pas une qualification globale. Archive vérifiée :
14 610 521 octets pour 53 866 710 octets logiques de scratch ; [nettoyage](cleanup.json)
limité aux fichiers archivés vérifiés. Builds configurés et références actives
conservés, aucune contraction globale du VHD annoncée.
