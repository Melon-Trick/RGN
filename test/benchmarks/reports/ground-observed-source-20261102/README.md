# Observation physique acquittée et nouvelle intention explicite

ARCH-001/KIN-001 — 2 novembre 2026 ; référence native `036cf6441`.
Les libellés du renderer sont livrés séparément dans `3c9e9bce9`.

PhysicsWorldAttempt possède déjà l’identité/génération du World après son
application réussie. observeAcknowledged utilise maintenant ce fait original
pour lire une observation actuelle : un crédit du ledger, succès préalable,
World présent et génération toujours courante. Refus typés sans rafraîchir le
stamp, intégrer, réserver ou rejouer. L’absence d’acquittement après un échec
ne prouve pas un rollback ; le reçu original d’application garde sa cause.
Les faits retournés possèdent leur token et leurs valeurs, sans retenir le
backend. Conservés plus tard, ils restent des données historiques.

Le composite privé acknowledgeGroundService branche cette lecture avant la
conversion linéaire et l’acquittement natif. Un refus physique ne touche pas
le reçu Native. L’appelant abandonne sa publication en sortant de la frame ;
une autre intention exige sa commande explicite, après libération du worker.
Le même World, la source, les propriétaires et le Service restent sérialisés
sans réentrée ni mutation pendant ce raccord. L’intervalle et le contrôle sont
ceux de l’application originale ; le corps doit satisfaire la capacité linéaire
fermée existante. Aucun réglage, mode, budget ou défaut nouveau.

La fixture partage maintenant son contexte possédé entre les jambes : mêmes
World/ledger/grant et admission d’un seul worker. Chaque jambe termine ses
baux avant la suivante. La fonction reçoit un callable synchrone et interdit
le retour d’une référence empruntée ; les autres emprunts n’échappent pas au
contrat. Les recherches/arrivées/arrêts existants sont réutilisés sans copie
ni modification d’algorithme. Les anciens tests Native de valeurs invalides
restent des contrôles de sa frontière ; le parcours hôte composé utilise la
lecture avec provenance.

## Validation ciblée

Un seul CTest lab-physics-branch, sur Windows et Linux, avant extraction,
témoin rouge, candidat et sources finales. Les mêmes arbres configurés sont
réutilisés. Aucun Java, Studio, benchmark ou corpus externe lancé : aucune
règle de routage ou de navigation publique modifiée.

Le témoin reconstitue le raccord de valeurs précédent : après une vraie mutation
de permission de sommeil à pose identique, il rend un résultat Native au lieu
du refus de source physique attendu. Le test échoue sur les deux OS. Ce témoin
montre la nécessité du read-set hôte ; Native attend toujours que l’hôte assure
la vérité et la fraîcheur de ses observations. La version temporaire reste dans
la preuve rouge uniquement, supprimée du code intégré.

30 cas/cinq catégories par OS, trois échelles et deux orientations. Chaque cas
exécute deux trajets entiers avec approche puis arrivée physique :60 trajets,
36 clôtures Native et24 refus de source. Les catégories sont source courante,
permission de sommeil modifiée, World déplacé puis ramené, vrai pas physique
supplémentaire et quota de lecture indisponible. Les mutations conservent pose
et vitesse vérifiées ; la génération les distingue. Après chaque issue, le
retour est une nouvelle requête explicite avec un nouvel identifiant.

5881 pas physiques par OS :3245 à l’aller,2630 au retour et six pas hôtes
supplémentaires. Ces six perturbations viennent de l’hôte, hors crédits de
la tentative de navigation ; leur temps compte dans l’échéance physique initiale.
Le ledger borne les opérations de navigation/replay/lecture documentées, pas
tout le travail indépendant de l’hôte. L’occupation initiale reste inchangée, hormis son horloge
observée qui avance normalement. Aucun renouvellement de rayon, de planning
ou de révision. Toutes les jambes restent dans le délai fini initial ; travail
cumulatif conservé, mémoire du worker rendue entre jambes. Six probes contrôlent
également observation avant application et après permission refusée :12 lectures
refusées, six refus d’application, aucun pas ou temps physique consommé.

12204 lignes historiques par OS sont exactes. Les reconstructions effectives
du propriétaire et du consommateur sont retenues et reliées aux sources finales.
Dix revues strictes/cognitives sur cinq unités sont propres ; imports de fixture
corrigés sans changer de seuil. Clang/Linux mesure le même WorldAttempt avant
et après :1424 octets. Aucun champ retenu ni quota supplémentaire. Aucune
qualification globale déduite de ce seul composant.

![Source de la première arrivée](source.png)

Bleu : première arrivée acquittée ; orange : refus avant Native. Six cas par
catégorie et OS, mêmes axes. Le retour explicitement autorisé clôture les30 cas
sur chaque OS. Les chiffres proviennent des sorties natives, sans trajectoire
inventée. Le renderer commun conserve son PNG historique exact sans options.

## Responsabilités et suites

Le propriétaire physique lit ses faits ; la composition hôte sélectionne les
propriétaires existants ; Service garde son admission et son cycle de vie.
Les préparateurs restent derrière leurs contrats injectés. Cette tranche
n’extrait pas une nouvelle famille de solveurs et ne crée aucune autorité
parallèle, bus, callback par calcul ou extension publique. Valeurs et résultats
typés portent leurs contrats de calcul/livraison synchrones.

O(1) propre à la lecture et au raccord, sans replay, modèle ou allocation propre.
Copie/refcount du token, coûts existants des requêtes Native, diagnostics,
callbacks et libérations gardent leurs limites séparées. Une lecture admise
débite un crédit ; le refus de quota ne dépasse pas son plafond. Aucun gain CPU
annoncé. Les bornes de mémoire excluent toujours les pools Jolt/RSS documentés.

Un agent dans une région exclusivement réservée, backend Jolt linéaire privé,
Ground de fixture ; aucune enveloppe de collision continue ou parking infini
certifiée. Les perturbations de World sont qualifiées ici ; éditions/provider,
contacts et dynamiques plus générales, admission dense et parités publiques
restent ouverts. Prochaine tranche : admission composée dense et observations
croisées, en conservant ces parcours individuels/perturbés. ARCH-001/KIN-001/
PLAN-001 restent partiels ; remaining128/222 et11 tickets, aucune case globale
close. Archive vérifiée avant retrait du scratch dédié16MiB ; pas de SDK,
arbre ou binaire dupliqué. storage.json décrit aussi la portée du contrôle /tmp.
Vérification locale : `python -B -X utf8 verify.py`.
