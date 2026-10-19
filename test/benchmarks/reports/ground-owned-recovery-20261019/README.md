# Récupération collective possédée : contre-exemple conservé

Qualification du 19 octobre 2026, référence `50607a4c`. **La variante est retirée
des sources de production et non intégrée.** Les trois grands replays avec
finalisation autorisée atteignent chacun 64 terminaux, mais le mélange sans
finalisation perd un terminal individuel historique. Un meilleur total ne
satisfait pas le garde de non-régression.

## Résultats des six grands replays

Résultats Windows et Linux identiques hors durées, sous les plafonds des scènes
conservées. Toutes les premières alertes et les événements d'arrivée individuels
historiques sont préservés ; les douze audits corporels/dynamiques passent. Les
verdicts natifs restent `failed`.

| Variante | Terminaux candidats | Observation |
| --- | ---: | --- |
| Aller, guidance | 46/64 | Essais supplémentaires, aucune fin supplémentaire |
| Aller, guidance et finalisation | 64/64 | Pas 1677, fins historiques conservées |
| Retour, guidance | 56/64 | Fins historiques conservées |
| Retour, guidance et finalisation | 64/64 | Pas 1840, fins historiques conservées |
| Mélange, guidance | 58/64 | Référence 46/64 ; terminal historique 56 perdu |
| Mélange, guidance et finalisation | 64/64 | Pas 1849, fins historiques conservées |

![Observations finales comparées](rejected-comparison.png)

Le mélange conserve 21 événements d'arrivée dans les deux rôles. Son gain net
de douze terminaux masque treize nouvelles fins et une perte. Ces compteurs
représentent des observations différentes : une fin tardive ne devient pas un
événement d'arrivée rétrospectif. La restriction privée aux seuls partenaires
stalled à l'entrée donne 52 terminaux mais perd sept anciennes fins ; elle est
également exclue, sans intégration ni réglage nouveau.

## Cause observée et portée du diagnostic

La capture native de l'agent 56 confirme une cible fine libre. Le jeu minimal
de cette cible avec les corps garés est d'environ 0,578 m. En revanche, la route
restante du contrôleur traverse le corps garé 35 : jeu signé −0,433 m. L'acteur
est au repos entre deux voisins garés, avec des jeux de 0,133 et 0,134 mm.
La route a changé de contexte d'occupation ; sa validité dans le terrain seul
ne certifie pas son accessibilité parmi ces corps.

![Poche de contact observée](contact-pocket.png)

Dans la limite planaire à jeu nul, la préférence est une combinaison négative
des deux normales de contact, avec coefficients positifs 0,04356 et 0,01736.
Exiger une projection strictement positive sur cette préférence exclut le cône
de sortie. Les jeux réels sont positifs : ce calcul caractérise une limite du
mérite local, **pas une impossibilité globale ni un nouvel algorithme complet**.
L'observateur est en lecture seule ; son lien témoin reproduit exactement le
rapporteur candidat. L'audit automatique initial a échoué sur deux imports
Python manquants ; l'audit hors ligne des sorties natives conservées confirme
tous les faits hors CPU sans nouvelle simulation ni modification de rapport.

La distinction est cohérente avec les contrats des méthodes de référence :
[CBS](https://doi.org/10.1016/j.artint.2014.11.006) repose sur une recherche de
routes de bas niveau sous contraintes ; une sélection de commandes locales ne
la remplace pas. La garantie finie de
[PIBT](https://www.ijcai.org/proceedings/2019/76) suppose une structure de graphe
avec cycles appropriés. Aucune de ces garanties n'est établie pour notre
catalogue continu de commandes et les corps définitivement garés. Cette
comparaison guide la suite, elle ne prouve pas la cause à elle seule.

Un second client privé utilise le provider Ground livré, le filtre géométrique
commun `StationarySphereChord` et le service de détours existant, sans déplacer
les corps. Le filtre seul refuse la route. Avec les huit propositions de côtés
par corps, les 464 propositions sont effectivement visitées (2 137 appels du
filtre), puis le provider conserve `noPath`. Aucune limite n'est relevée et
aucune publication n'est faite ; cette couverture finie ne prouve pas
l'impossibilité de la scène. La capture et les conteneurs du client de diagnostic
ne constituent pas une qualification de mémoire de production.
Les options de cette sonde proviennent de `ActorDefinition::query`, avant les
adaptations du runner ; ce n'est pas un rejeu du contrat `effective_query` de
l'acteur ni de la politique de guidance. Le filtre utilise le rayon corporel
capturé. Le refus motive un diagnostic de couverture, sans qualifier une
réparation physique ou une limite du solveur sous la configuration de guidance.

Le graphe exact de recouvrement des disques d'occupation dans le plan horizontal
contient 44 arêtes ; quatre cycles fondamentaux examinés ne donnent pas de
certificat séparateur entre départ et cible. C'est un diagnostic supplémentaire,
sans certificat de terrain ni preuve de route exécutable.

## Cinq catégories vérifiées

1. **Contexte et transactions candidats.** Six contrats ciblés initiaux puis
   six finaux par plateforme ; captures immuables, admissions synchrone/worker,
   mondes indépendants, refus/stale/annulation, transfert de cohorte, retraite
   stationnaire et douze chaînes de dépendances. Régression rouge/vert de
   transfert conservée. Sources candidates et patch archivés, non livrés.
2. **Consommateurs et architecture candidats.** 41 contrats par plateforme,
   Java FFM/build/publication, puis six frontières finales et Java/publication ;
   desktop Windows compilé. Douze contrôles Clang/tidy passent après extraction
   de responsabilités ; dépassement hérité 37 et intermédiaire 27 conservés.
   ASan/UBSan partiels couvrent transaction, recherche et client, sans prétendre
   instrumenter tous les objets liés.
3. **Histoire conservée.** Par plateforme, 108 rapports/768 arrivées,
   27 rapports Ground/96 arrivées et huit catalogues CBS bornés/192 arrivées.
   Faits conservés hors durées et ajout fixe audité de huit octets sur deux
   compteurs mémoire ; tous les deltas bruts sont conservés.
4. **Contre-exemple étendu.** Les six grands replays par plateforme gardent
   leurs alertes et passent les audits sûrs, mais le garde de progression est
   rouge sur le mélange sans finalisation. Ablation à partenaires stalled et
   instantané natif confirment les limites ; images inspectées. Aucun seuil,
   budget, collision ou garde individuel n'est assoupli.
5. **Retrait et restauration.** Sources candidates vérifiées par SHA-256 avant
   retrait, patch et instantanés conservés. Restauration du noyau et des bindings
   à la référence, puis reconstruction/tests appropriés et comparaison des
   archives/rapporteurs ; résultats exacts dans `qualification.json`.
   Treize contrats Windows et douze Linux, ainsi que Java FFM/build/publication
   par plateforme, passent sur cette restauration ; le desktop Windows compile.
   Les archives natives retrouvent leur empreinte de référence. Le rapporteur
   Windows conserve tous ses octets hors horodatage et somme de contrôle PE ;
   ces deux champs de métadonnées sont audités séparément, sans modifier le binaire.

Vingt exécutables de benchmark sont identiques à leurs références ; avoidance
change. Sa qualification temporelle candidate n'est pas exécutée après le
contre-exemple fonctionnel : **aucun passage performance, gain CPU ou nouvelle
flamme candidate n'est revendiqué**. Les coûts supplémentaires des grands
replays restent visibles : aller sans finalisation, 7 728 271→13 359 351 pas
prévisionnels et 30 513 646→69 808 428 checks de paires, sans nouvelle fin.

Les métadonnées dérivées de certains premiers replays portaient une étiquette
`initial-owned-cache` dans un champ nommé `source_sha256`. Versions initiales
conservées, champs dérivés corrigés avec empreinte du manifeste source ; aucune
sortie native modifiée.

## Suite

Qualifier une réparation de route face aux occupations fixes, derrière les
contrats partagés de requête et d'exécution ; prouver un détour faisable sur
l'instantané avant toute intégration. Le port `QueryWaypointProposals` et le
service `planWaypointRoute` sont déjà raccordés au provider Ground : qualifier
leur couverture finie avant toute nouvelle API, sans recopier la recherche.
Préserver les corps garés, les régions et
permissions choisies, les plafonds et les succès individuels. Ne pas ajouter
d'autre heuristique de commandes pour simplement faire passer ces identités.
Neuf refus locaux, PLAN-001 et ARCH-001 restent ouverts/partiels ; CBS borné
conserve son périmètre livré. Aucune qualification globale Studio ou GUI
interactive n'est établie.
