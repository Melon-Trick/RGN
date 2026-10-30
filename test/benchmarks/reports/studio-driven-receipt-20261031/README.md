# Reçu piloté consommé par Studio

31 octobre 2026 — ARCH-001/KIN-001, référence `7a0a9afb`. Studio transporte les
faits des producteurs natifs avec le corps proposé, puis publié. Aucun mode,
algorithme, réglage, budget numérique ou capacité physique n'est ajouté.

`DynamicsFrame` devient une valeur possédée par le sous-package acteurs,
avec ses trois membres historiques et le reçu optionnel commun. L'ancien alias
du résultat natif est remplacé ; `ActorObservation` utilise ce même type pour
éviter de perdre les faits lors d'une capture/restauration. Il n'existe aucun
champ parallèle « dernière origine » ni origine reconstruite depuis le statut
ou `modelSteps`.

Les trois producteurs gardent leurs propriétaires :

- L'exécution réservée fournit son origine via la surcharge native commune ;
  Studio ne lui fabrique aucun certificat de segment.
- `ActionSession::drive` appelle la surcharge publique du service et conserve
  le reçu du segment effectivement préparé, avant changement de curseur.
- Le port du fitter appelle réellement `driveMotionModel`, puis rapporte ce
  producteur après succès, sans lui attribuer de certificat de terrain.

Le candidat est porté par `proposedDynamics`. Les vérifications corporelles et
de réservation restent avant la publication existante. Le reçu est copié dans
le même commit que le corps, après tous les callbacks de synchronisation ;
refus/exception ne publient aucun préfixe. La publication d'un acteur sans
nouveau corps dynamique vide son reçu. Les acteurs inchangés gardent leur
dernière observation ; les snapshots et la timeline sont des faits historiques,
jamais de nouvelles commandes. Aucun reçu n'entre dans le calcul du pas suivant.

Intent/Candidate/Admission conservent leurs propriétaires existants ; les faits
de Certificate ne deviennent pas une autorité. Runner garde la publication du
corps. Contact, maintien de parking, application et observation physique restent
des contrats à qualifier ; le reçu ne certifie aucun de ces comportements.

La comparaison du read-set inclut présence, origine et les trois identités de
source, à coût fixe O(1), sans allocation/callback/cache. Les copies restent
triviales et sans exception au commit. Le reçu optionnel ajoute48 octets par
payload : slot de publication248→296, deux slots496→592 ; le ledger borné du
témoin à un acteur passe400→448. Les plafonds utilisateur restent inchangés,
y compris le refus à un octet. Le stockage courant/staging reste O(A), l'histoire
O(A×F), pour A acteurs et F frames retenues ; les calculs existants basés sur
`sizeof` prennent le nouveau payload en compte. Aucun gain de mémoire ou CPU
n'est revendiqué.

Le rapport ajoute seulement `step_receipt` aux payloads concernés : origine
native numérique et certificat optionnel, avec identités non signées complètes.
Six noms appartiennent au catalogue `dynamics` et à son header généré. Les
anciens champs et scènes restent conservés ; une absence n'invente aucune clé
de reçu. La timeline conserve la valeur avec son corps original, sans réécrire
une capture lors d'une observation suivante.

## Qualification ciblée

Sept seuls CTests passent avant/après par OS : dynamique, parcours composés,
publication d'acteur/groupe, admission, enregistrement et catalogue des clés.
Douze tests du seul fichier Python de sélection passent également. Une dernière
extension du compteur de la fixture composée et du scope dédié est rejouée
seule par `studio-driven-receipt-journeys`, avec les douze tests Python : aucun
code de production ne change entre ces cohortes. Les21 empreintes finales sont
conservées ; la revue de la seule fixture modifiée est répétée.

![Cinq contrats de transport contrôlés](outcomes.png)

La table compte30 variantes de publication (cinq origines, trois échelles,
deux ordres), sept mutations du read-set, dix encodages JSON, deux frames
historiques indépendantes et huit parcours composés par OS. Les36 refus de
synchronisation et trois échecs d'allocation historiques vérifient aussi les
reçus non publiés. Les limites de trace/workspace et les anciennes validations
de corps/contrôles/support restent actives.

Les huit parcours composés observent4476 reçus modèle et1708 d'action par OS,
avec36 parkings Windows/32Linux. Le comptage complet ne trouve ni attente,
acquittement au repos ni absence sur ces parcours. La différence était déjà
présente dans la référence : les deux parcours inversés de parkour terminent
en1028 frames/17,1333s Windows contre1026/17,1s Linux. Les sorties historiques
restent exactement égales avant/après dans chaque OS ; aucune égalité de
cadence entre plateformes n'est revendiquée. Les cinq origines sont couvertes
comme valeurs dans la publication/JSON ; les producteurs natifs C++/C/Java ont
leurs qualifications distinctes.

Les53 JSON par OS sont tous régénérés par les tests concernés. Leurs anciens
champs sont identiques hors mesures CPU et hausse du stockage réellement
chargé ; les19 ajouts de reçu sont classifiés séparément. Les traces, états,
contrôles, parcours, refus et métriques physiques restent conservés. Le temps
du garde lexical Python est comparé séparément de ses douze résultats.

Douze unités passent la revue stricte ; les nouvelles fonctions restent sous
le seuil cognitif. Cinq scores hérités sont reproduits depuis Git et inchangés :
`prepareActorCommands`27, `saveRunReport`134, `reservedContracts`48,
`runnerContracts`35 et le `main` composé129. Les assertions du reçu ont leur
propre propriétaire de test, sans relever ces scores. Les includes directs
signalés sont réparés, sans suppression de diagnostic. Ces dettes restent sous
ARCH-001/LINT-002 ; aucune revue cognitive globale passante déduite.

L'archive conserve commandes, diagnostics, comparaisons, référence JSON
compressée par OS et scripts. Aucun second arbre complet de scènes/traces après
modification n'est copié : les sorties courantes sont comparées directement à
la référence, puis leurs écarts/empreintes sont retenus. `archive.json` vérifie
les membres avant retrait ; `storage.json` constate le nettoyage, builds et
références actives préservés. Le préflight Clang trop précoce et les erreurs des
scripts de réparation sont conservés comme diagnostics, jamais comme passes.

Suite : raccord et qualification des capacités physiques de contact/parking,
avec les refus Ground existants. Aucun nouveau passage GUI, Lab, Java, Recast,
benchmark, navigation dense générale ou conformité architecturale globale.
Compteur128/222,94 ouverts,11 tickets actifs ; aucune case composite close.
